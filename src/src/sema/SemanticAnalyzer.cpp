#include "stratos/SemanticAnalyzer.h"
#include "stratos/Lexer.h"
#include "stratos/Parser.h"
#include "stratos/NativeRegistry.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <filesystem>
#ifdef __linux__
#include <unistd.h>
#endif
#include <algorithm>

namespace stratos {

// What a call of the function has to supply
static void noteParameters(Symbol& symbol, const FunctionDecl& decl) {
    for (const auto& param : decl.parameters) {
        symbol.paramNames.push_back(param.name.lexeme);
        if (param.isVariadic) symbol.isVariadic = true;
        else if (!param.defaultValue) symbol.requiredParams = symbol.paramNames.size();
    }
}

SemanticAnalyzer::SemanticAnalyzer(std::string root, MemoryModeConfig memConfig)
    : projectRoot(root), memoryConfig(memConfig) {
    defineNativeFunctions();
}

void SemanticAnalyzer::defineNativeFunctions() {
    // Don't pre-define 'print' or 'println' - they're defined in std/io/console.st
    // symbolTable.define(Symbol::Function("print", {"any"}, "void"));
    // symbolTable.define(Symbol::Function("println", {"any"}, "void"));

    // Define standard types/constructors
    // Optional / Result constructors: Some(v), Ok(v), Err(e). Also patterns in `when`.
    symbolTable.define(Symbol::Function("Some", {"any"}, "any", true));
    symbolTable.define(Symbol::Function("Ok", {"any"}, "any", true));
    symbolTable.define(Symbol::Function("Err", {"any"}, "any", true));
    symbolTable.define(Symbol::Variable("None", "Optional", false, true));
    symbolTable.define(Symbol::Variable("nil", "nil", false, true)); // nil literal
    symbolTable.define(Symbol::Variable("null", "nil", false, true)); // null: documented synonym of nil
    symbolTable.define(Symbol::Function("Array", {}, "any", true)); // Generic array constructor

    // Define Result and Optional as types with static factory methods
    symbolTable.define(Symbol::Class("Result", "type", true)); // Result type for error handling
    symbolTable.define(Symbol::Class("Optional", "type", true)); // Optional type for nullable values

    // Internal intrinsics

    // Built-in Error type: Error("message") with a public `message` field.
    // (std/io declares its own `class Error` with the same shape, which replaces these members.)
    symbolTable.define(Symbol::Class("Error", "Error", true));
    classMembers["Error"]["message"] = Symbol::Variable("message", "string", true, true);

    // Register Native/Built-in Types and their Methods
    
    // --- Array ---
    auto& arrayMethods = classMembers["Array"];
    // Note: We use "any" for generic return types for now
    arrayMethods["length"] = Symbol::Function("length", {}, "int");
    arrayMethods["add"] = Symbol::Function("add", {"any"}, "void");
    arrayMethods["isEmpty"] = Symbol::Function("isEmpty", {}, "bool");
    arrayMethods["first"] = Symbol::Function("first", {}, "any");
    arrayMethods["last"] = Symbol::Function("last", {}, "any");
    arrayMethods["join"] = Symbol::Function("join", {"string"}, "string");
    arrayMethods["contains"] = Symbol::Function("contains", {"any"}, "bool");
    arrayMethods["indexOf"] = Symbol::Function("indexOf", {"any"}, "int");
    arrayMethods["reverse"] = Symbol::Function("reverse", {}, "Array");
    arrayMethods["clear"] = Symbol::Function("clear", {}, "Array");
    arrayMethods["forEach"] = Symbol::Function("forEach", {"Function"}, "void");
    arrayMethods["map"] = Symbol::Function("map", {"Function"}, "Array");
    arrayMethods["filter"] = Symbol::Function("filter", {"Function"}, "Array");

    // Alias "array" (lowercase) to "Array"
    classMembers["array"] = arrayMethods;

    // --- Map ---
    // Note: maps.create() returns "map<...>", so we register "map"
    auto& mapMethods = classMembers["map"];
    mapMethods["set"] = Symbol::Function("set", {"any", "any"}, "map");
    mapMethods["put"] = Symbol::Function("put", {"any", "any"}, "map"); // Alias for set
    mapMethods["get"] = Symbol::Function("get", {"any"}, "any");
    mapMethods["remove"] = Symbol::Function("remove", {"any"}, "map");
    mapMethods["has"] = Symbol::Function("has", {"any"}, "bool");
    mapMethods["containsKey"] = Symbol::Function("containsKey", {"any"}, "bool"); // Alias for has
    mapMethods["size"] = Symbol::Function("size", {}, "int");
    mapMethods["length"] = Symbol::Function("length", {}, "int"); // Alias for size
    mapMethods["isEmpty"] = Symbol::Function("isEmpty", {}, "bool");
    mapMethods["keys"] = Symbol::Function("keys", {}, "Array");
    mapMethods["values"] = Symbol::Function("values", {}, "Array");
    mapMethods["clear"] = Symbol::Function("clear", {}, "map");
    mapMethods["first"] = Symbol::Function("first", {}, "any");
    mapMethods["last"] = Symbol::Function("last", {}, "any");
    mapMethods["firstValue"] = Symbol::Function("firstValue", {}, "any");
    mapMethods["lastValue"] = Symbol::Function("lastValue", {}, "any");
    mapMethods["merge"] = Symbol::Function("merge", {"map"}, "map");
    mapMethods["entries"] = Symbol::Function("entries", {}, "Array");
    mapMethods["containsValue"] = Symbol::Function("containsValue", {"any"}, "bool");
    mapMethods["fromEntries"] = Symbol::Function("fromEntries", {"Array"}, "map");
    mapMethods["forEach"] = Symbol::Function("forEach", {"Function"}, "void");

    // Alias "Map" (capitalized) to "map"
    classMembers["Map"] = mapMethods;

    // --- String ---
    auto& stringMethods = classMembers["string"];
    stringMethods["length"] = Symbol::Function("length", {}, "int");
    stringMethods["split"] = Symbol::Function("split", {"string"}, "Array");
    stringMethods["repeat"] = Symbol::Function("repeat", {"int"}, "string");
    stringMethods["trim"] = Symbol::Function("trim", {}, "string");
    stringMethods["toUpper"] = Symbol::Function("toUpper", {}, "string");
    stringMethods["toLower"] = Symbol::Function("toLower", {}, "string");
    stringMethods["startsWith"] = Symbol::Function("startsWith", {"string"}, "bool");
    stringMethods["endsWith"] = Symbol::Function("endsWith", {"string"}, "bool");
    stringMethods["replace"] = Symbol::Function("replace", {"string", "string"}, "string");
    stringMethods["replaceFirst"] = Symbol::Function("replaceFirst", {"string", "string"}, "string");

    // --- IO Module ---
    auto& fileMethods = classMembers["File"];
    fileMethods["readAll"] = Symbol::Function("readAll", {}, "string");
    fileMethods["readLine"] = Symbol::Function("readLine", {}, "string");
    fileMethods["write"] = Symbol::Function("write", {"string"}, "Result"); // Result<int, Error>
    fileMethods["close"] = Symbol::Function("close", {}, "void");
    // Fields
    fileMethods["path"] = Symbol::Variable("path", "string", false, true);
    fileMethods["handle"] = Symbol::Variable("handle", "int", false, true);

    auto& resultMethods = classMembers["Result"];
    resultMethods["ok"] = Symbol::Function("ok", {}, "bool");
    resultMethods["err"] = Symbol::Function("err", {}, "any"); // Generic E
    resultMethods["unwrap"] = Symbol::Function("unwrap", {}, "any"); // Generic T
    resultMethods["unwrapOr"] = Symbol::Function("unwrapOr", {"any"}, "any");
    resultMethods["isOk"] = Symbol::Variable("isOk", "bool", false, true);
    resultMethods["value"] = Symbol::Variable("value", "any", false, true);
    resultMethods["error"] = Symbol::Variable("error", "any", false, true);

    auto& optionalMethods = classMembers["Optional"];
    optionalMethods["isSome"] = Symbol::Function("isSome", {}, "bool");
    optionalMethods["isNone"] = Symbol::Function("isNone", {}, "bool");
    optionalMethods["unwrap"] = Symbol::Function("unwrap", {}, "any");
    optionalMethods["unwrapOr"] = Symbol::Function("unwrapOr", {"any"}, "any");
    optionalMethods["hasValue"] = Symbol::Variable("hasValue", "bool", false, true);
    optionalMethods["value"] = Symbol::Variable("value", "any", false, true);

    // Concurrent types
    auto& waitGroupMethods = classMembers["WaitGroup"];
    waitGroupMethods["add"] = Symbol::Function("add", {"int"}, "void");
    waitGroupMethods["done"] = Symbol::Function("done", {}, "void");
    waitGroupMethods["wait"] = Symbol::Function("wait", {}, "void");
    waitGroupMethods["count"] = Symbol::Variable("count", "int", false, true);

    auto& mutexMethods = classMembers["Mutex"];
    mutexMethods["lock"] = Symbol::Function("lock", {}, "void");
    mutexMethods["unlock"] = Symbol::Function("unlock", {}, "void");
    mutexMethods["tryLock"] = Symbol::Function("tryLock", {}, "bool");
    mutexMethods["locked"] = Symbol::Variable("locked", "bool", false, true);

    auto& channelMethods = classMembers["Channel"];
    channelMethods["send"] = Symbol::Function("send", {"any"}, "bool");
    channelMethods["receive"] = Symbol::Function("receive", {}, "Optional");
    channelMethods["close"] = Symbol::Function("close", {}, "void");
    channelMethods["isClosed"] = Symbol::Function("isClosed", {}, "bool");
    channelMethods["capacity"] = Symbol::Variable("capacity", "int", false, true);
    channelMethods["closed"] = Symbol::Variable("closed", "bool", false, true);

    auto& workerPoolMethods = classMembers["WorkerPool"];
    workerPoolMethods["submit"] = Symbol::Function("submit", {"any"}, "void");
    workerPoolMethods["close"] = Symbol::Function("close", {}, "void");
    workerPoolMethods["results"] = Symbol::Variable("results", "Channel", false, true);
    workerPoolMethods["numWorkers"] = Symbol::Variable("numWorkers", "int", false, true);

    auto& fileInfoMethods = classMembers["FileInfo"];
    fileInfoMethods["getName"] = Symbol::Function("getName", {}, "string", true);
    fileInfoMethods["getSize"] = Symbol::Function("getSize", {}, "int", true);
    fileInfoMethods["getIsDir"] = Symbol::Function("getIsDir", {}, "bool", true);
    fileInfoMethods["getModTime"] = Symbol::Function("getModTime", {}, "int", true);
    fileInfoMethods["fileName"] = Symbol::Variable("fileName", "string", false, true);
    fileInfoMethods["size"] = Symbol::Variable("size", "int", false, true);
    fileInfoMethods["isDir"] = Symbol::Variable("isDir", "bool", false, true);
    fileInfoMethods["modTime"] = Symbol::Variable("modTime", "int", false, true);

    auto& errorMethods = classMembers["Error"];
    errorMethods["message"] = Symbol::Variable("message", "string", false, true); // public field

    // --- Net Module ---
    auto& connMethods = classMembers["Conn"];
    connMethods["read"] = Symbol::Function("read", {"Array"}, "int");
    connMethods["write"] = Symbol::Function("write", {"Array"}, "int");
    connMethods["readString"] = Symbol::Function("readString", {"int"}, "string");
    connMethods["writeString"] = Symbol::Function("writeString", {"string"}, "int");
    connMethods["close"] = Symbol::Function("close", {}, "void");
    connMethods["setTimeout"] = Symbol::Function("setTimeout", {"int"}, "void");

    auto& listenerMethods = classMembers["Listener"];
    listenerMethods["accept"] = Symbol::Function("accept", {}, "Result");
    listenerMethods["close"] = Symbol::Function("close", {}, "void");

    auto& udpConnMethods = classMembers["UDPConn"];
    udpConnMethods["readFrom"] = Symbol::Function("readFrom", {"Array"}, "Pair");
    udpConnMethods["writeTo"] = Symbol::Function("writeTo", {"Array", "string", "int"}, "int");
    udpConnMethods["close"] = Symbol::Function("close", {}, "void");

    auto& ipAddrMethods = classMembers["IPAddr"];
    ipAddrMethods["toString"] = Symbol::Function("toString", {}, "string");
    ipAddrMethods["isIPv4"] = Symbol::Function("isIPv4", {}, "bool");
    ipAddrMethods["isIPv6"] = Symbol::Function("isIPv6", {}, "bool");

    auto& tcpServerMethods = classMembers["TCPServer"];
    tcpServerMethods["start"] = Symbol::Function("start", {}, "void");
    tcpServerMethods["stop"] = Symbol::Function("stop", {}, "void");

    auto& udpServerMethods = classMembers["UDPServer"];
    udpServerMethods["start"] = Symbol::Function("start", {}, "void");
    udpServerMethods["stop"] = Symbol::Function("stop", {}, "void");

    // --- Regex Module ---
    auto& matchMethods = classMembers["Match"];
    matchMethods["text"] = Symbol::Variable("text", "string", false, true);
    matchMethods["start"] = Symbol::Variable("start", "int", false, true);
    matchMethods["end"] = Symbol::Variable("end", "int", false, true);
    matchMethods["groups"] = Symbol::Variable("groups", "Array", false, true);

    auto& matchInfoMethods = classMembers["MatchInfo"];
    matchInfoMethods["text"] = Symbol::Variable("text", "string", false, true);
    matchInfoMethods["start"] = Symbol::Variable("start", "int", false, true);
    matchInfoMethods["end"] = Symbol::Variable("end", "int", false, true);
    matchInfoMethods["length"] = Symbol::Variable("length", "int", false, true);

    auto& regexMethods = classMembers["Regex"];
    regexMethods["pattern"] = Symbol::Variable("pattern", "string", false, true);
    regexMethods["flags"] = Symbol::Variable("flags", "int", false, true);
    regexMethods["valid"] = Symbol::Variable("valid", "bool", false, true);

    // --- Time Module ---
    auto& timeMethods = classMembers["Time"];
    timeMethods["year"] = Symbol::Function("year", {}, "int");
    timeMethods["month"] = Symbol::Function("month", {}, "int");
    timeMethods["day"] = Symbol::Function("day", {}, "int");
    timeMethods["hour"] = Symbol::Function("hour", {}, "int");
    timeMethods["minute"] = Symbol::Function("minute", {}, "int");
    timeMethods["second"] = Symbol::Function("second", {}, "int");
    timeMethods["millisecond"] = Symbol::Function("millisecond", {}, "int");
    timeMethods["format"] = Symbol::Function("format", {"string"}, "string");
    timeMethods["add"] = Symbol::Function("add", {"Duration"}, "Time");
    timeMethods["sub"] = Symbol::Function("sub", {"Time"}, "Duration");
    timeMethods["before"] = Symbol::Function("before", {"Time"}, "bool");
    timeMethods["after"] = Symbol::Function("after", {"Time"}, "bool");
    timeMethods["equals"] = Symbol::Function("equals", {"Time"}, "bool");
    timeMethods["unix"] = Symbol::Function("unix", {}, "int");
    timeMethods["timestamp"] = Symbol::Variable("timestamp", "int", false, true);

    auto& durationMethods = classMembers["Duration"];
    durationMethods["getHours"] = Symbol::Function("getHours", {}, "double");
    durationMethods["getMinutes"] = Symbol::Function("getMinutes", {}, "double");
    durationMethods["getSeconds"] = Symbol::Function("getSeconds", {}, "double");
    durationMethods["getMilliseconds"] = Symbol::Function("getMilliseconds", {}, "int");
    durationMethods["add"] = Symbol::Function("add", {"Duration"}, "Duration");
    durationMethods["sub"] = Symbol::Function("sub", {"Duration"}, "Duration");
    durationMethods["value"] = Symbol::Variable("value", "int", false, true);

    auto& tickerMethods = classMembers["Ticker"];
    tickerMethods["stop"] = Symbol::Function("stop", {}, "void");

    auto& timerMethods = classMembers["Timer"];
    timerMethods["stop"] = Symbol::Function("stop", {}, "void");
    timerMethods["reset"] = Symbol::Function("reset", {"Duration"}, "void");

    // --- Pair ---
    auto& pairMethods = classMembers["Pair"];
    pairMethods["first"] = Symbol::Variable("first", "any", false, true);
    pairMethods["second"] = Symbol::Variable("second", "any", false, true);
}

bool SemanticAnalyzer::analyze(const std::vector<std::unique_ptr<Stmt>>& statements) {
    hadError = false;

    // Zero-th pass: Register all packages present in the compilation unit as loaded
    for (const auto& stmt : statements) {
        if (auto* pkgDecl = dynamic_cast<PackageDecl*>(stmt.get())) {
            // Check if already in loadedModules to avoid duplicates (e.g. multiple files in same package)
            if (std::find(loadedModules.begin(), loadedModules.end(), pkgDecl->name.lexeme) == loadedModules.end()) {
                loadedModules.push_back(pkgDecl->name.lexeme);
            }
        }
    }

    // First pass: Collect all function, class, and enum declarations (including inside packages)
    for (size_t i = 0; i < statements.size(); ++i) {
        if (!statements[i]) continue;

        // Check for PackageDecl and process its contents
        if (auto* pkgDecl = dynamic_cast<PackageDecl*>(statements[i].get())) {
            // Debug statements removed First pass - Processing PackageDecl '" << pkgDecl->name.lexeme << "' with " << pkgDecl->declarations.size() << " declarations" << std::endl;
            for (const auto& decl : pkgDecl->declarations) {
                if (auto* funcDecl = dynamic_cast<FunctionDecl*>(decl.get())) {
                    std::vector<std::string> paramTypes;
                    for (const auto& param : funcDecl->parameters) {
                        paramTypes.push_back(param.type);
                    }
                    Symbol funcSymbol = Symbol::Function(funcDecl->name.lexeme, paramTypes, funcDecl->returnType, funcDecl->isPublic, funcDecl->isAsync, funcDecl->name.line, funcDecl->name.column, funcDecl->name.file);
                    funcSymbol.checkArguments = true;
                    noteParameters(funcSymbol, *funcDecl);
                    // A package of the project, analysed together with the program (`stratos
                    // run .`): what `use` would record about it, so that its private
                    // functions stay private here too
                    if (pkgDecl->name.lexeme != "main") noteModuleFunction(pkgDecl->name.lexeme, *funcDecl);
                    if (!noteFunctionBody(*funcDecl)) {
                        error(funcDecl->name, "Function '" + funcDecl->name.lexeme + "' is already defined in this file.");
                    }
                    if (!symbolTable.define(funcSymbol)) {
                        // Allow forward declaration (no body) to be replaced by implementation (has body)
                        if (funcDecl->body) {
                            // This is an implementation — update the existing forward declaration
                            symbolTable.update(funcDecl->name.lexeme, funcSymbol);
                        } else {
                            // Both are declarations or both are implementations — error
                            auto existing = symbolTable.resolve(funcDecl->name.lexeme);
                            std::string loc = "";
                            if (existing) {
                                if (existing->line > 0) {
                                    std::filesystem::path p(existing->file.empty() ? "" : existing->file);
                                    std::string fileName = p.filename().string();
                                    loc = " (previously defined at ";
                                    if (!fileName.empty()) {
                                        loc += fileName + ":";
                                    }
                                    loc += std::to_string(existing->line) + ":" + std::to_string(existing->column) + ")";
                                } else if (!existing->file.empty()) {
                                    std::filesystem::path p(existing->file);
                                    loc = " (previously defined in " + p.filename().string() + ")";
                                }
                            }
                            error(funcDecl->name, "Function '" + funcDecl->name.lexeme + "' is already defined." + loc);
                        }
                    }
                } else if (auto* classDecl = dynamic_cast<ClassDecl*>(decl.get())) {
                    // Debug statements removed First pass - Found ClassDecl '" << classDecl->name.lexeme << "' in package" << std::endl;
                    // Debug statements removed Attempting to define class symbol..." << std::endl;
                    if (!symbolTable.define(Symbol::Class(classDecl->name.lexeme, classDecl->name.lexeme, false, classDecl->name.line, classDecl->name.column, classDecl->name.file))) {
                        auto existing = symbolTable.resolve(classDecl->name.lexeme);
                        std::string loc = "";
                        if (existing) {
                            if (existing->line > 0) {
                                std::filesystem::path p(existing->file.empty() ? "" : existing->file);
                                std::string fileName = p.filename().string();
                                loc = " (previously defined at ";
                                if (!fileName.empty()) {
                                    loc += fileName + ":";
                                }
                                loc += std::to_string(existing->line) + ":" + std::to_string(existing->column) + ")";
                            } else if (!existing->file.empty()) {
                                std::filesystem::path p(existing->file);
                                loc = " (previously defined in " + p.filename().string() + ")";
                            }
                        }
                        error(classDecl->name, "Class '" + classDecl->name.lexeme + "' is already defined." + loc);
                    }
                    noteClassShape(*classDecl);
                    // Register members
                    // std::cout << "DEBUG: Registering class " << classDecl->name.lexeme << " with " << classDecl->methods.size() << " members" << std::endl;
                    for (const auto& member : classDecl->methods) {
                         if (auto* func = dynamic_cast<FunctionDecl*>(member.get())) {
                             std::vector<std::string> pTypes;
                             for (const auto& p : func->parameters) pTypes.push_back(p.type);
                             Symbol sym = Symbol::Function(func->name.lexeme, pTypes, func->returnType, func->isPublic, func->isAsync, func->name.line, func->name.column, func->name.file);
                             classMembers[classDecl->name.lexeme][func->name.lexeme] = sym;
                         } else if (auto* var = dynamic_cast<VarDecl*>(member.get())) {
                             Symbol sym = Symbol::Variable(var->name.lexeme, var->typeName, var->isMutable, var->isPublic, var->name.line, var->name.column, var->name.file); 
                             classMembers[classDecl->name.lexeme][var->name.lexeme] = sym;
                         }
                    }
                } else if (auto* enumDecl = dynamic_cast<EnumDecl*>(decl.get())) {
                    noteEnum(*enumDecl);
                    if (!symbolTable.define(Symbol::Class(enumDecl->name.lexeme, enumDecl->name.lexeme, false, enumDecl->name.line, enumDecl->name.column, enumDecl->name.file))) {
                        auto existing = symbolTable.resolve(enumDecl->name.lexeme);
                        std::string loc = "";
                        if (existing) {
                            if (existing->line > 0) {
                                std::filesystem::path p(existing->file.empty() ? "" : existing->file);
                                std::string fileName = p.filename().string();
                                loc = " (previously defined at ";
                                if (!fileName.empty()) {
                                    loc += fileName + ":";
                                }
                                loc += std::to_string(existing->line) + ":" + std::to_string(existing->column) + ")";
                            } else if (!existing->file.empty()) {
                                std::filesystem::path p(existing->file);
                                loc = " (previously defined in " + p.filename().string() + ")";
                            }
                        }
                        error(enumDecl->name, "Enum '" + enumDecl->name.lexeme + "' is already defined." + loc);
                    }
                    for (const auto& value : enumDecl->values) {
                        std::string fullName = enumDecl->name.lexeme + "." + value.lexeme;
                        symbolTable.define(Symbol::Variable(fullName, enumDecl->name.lexeme, false));
                    }
                }
            }
            continue;
        }

        // Only process declarations, not their bodies (for top-level non-packaged code)
        if (auto* funcDecl = dynamic_cast<FunctionDecl*>(statements[i].get())) {
            std::vector<std::string> paramTypes;
            for (const auto& param : funcDecl->parameters) {
                paramTypes.push_back(param.type);
            }
            Symbol funcSymbol = Symbol::Function(funcDecl->name.lexeme, paramTypes, funcDecl->returnType, funcDecl->isPublic, funcDecl->isAsync, funcDecl->name.line, funcDecl->name.column, funcDecl->name.file);
            funcSymbol.checkArguments = true;
            noteParameters(funcSymbol, *funcDecl);
            if (!noteFunctionBody(*funcDecl)) {
                error(funcDecl->name, "Function '" + funcDecl->name.lexeme + "' is already defined in this file.");
            }
            if (!symbolTable.define(funcSymbol)) {
                // Allow forward declaration to be replaced by implementation
                if (funcDecl->body) {
                    symbolTable.update(funcDecl->name.lexeme, funcSymbol);
                } else {
                    auto existing = symbolTable.resolve(funcDecl->name.lexeme);
                    std::string loc = "";
                    if (existing) {
                        if (existing->line > 0) {
                            loc = " (previously defined at line " + std::to_string(existing->line);
                            if (!existing->file.empty()) {
                                loc += " in " + existing->file;
                            }
                            loc += ")";
                        } else if (!existing->file.empty()) {
                            loc = " (previously defined in " + existing->file + ")";
                        }
                    }
                    error(funcDecl->name, "Function '" + funcDecl->name.lexeme + "' is already defined." + loc);
                }
            }
        } else if (auto* classDecl = dynamic_cast<ClassDecl*>(statements[i].get())) {
            if (!symbolTable.define(Symbol::Class(classDecl->name.lexeme, classDecl->name.lexeme, false, classDecl->name.line, classDecl->name.column, classDecl->name.file))) {
                auto existing = symbolTable.resolve(classDecl->name.lexeme);
                std::string loc = "";
                if (existing) {
                    if (existing->line > 0) {
                        std::filesystem::path p(existing->file.empty() ? "" : existing->file);
                        std::string fileName = p.filename().string();
                        loc = " (previously defined at ";
                        if (!fileName.empty()) {
                            loc += fileName + ":";
                        }
                        loc += std::to_string(existing->line) + ":" + std::to_string(existing->column) + ")";
                    } else if (!existing->file.empty()) {
                        std::filesystem::path p(existing->file);
                        loc = " (previously defined in " + p.filename().string() + ")";
                    }
                }
                error(classDecl->name, "Class '" + classDecl->name.lexeme + "' is already defined." + loc);
            }
            noteClassShape(*classDecl);
            // Register members
            for (const auto& member : classDecl->methods) {
                    if (auto* func = dynamic_cast<FunctionDecl*>(member.get())) {
                        std::vector<std::string> pTypes;
                        for (const auto& p : func->parameters) pTypes.push_back(p.type);
                        Symbol sym = Symbol::Function(func->name.lexeme, pTypes, func->returnType, func->isPublic, func->isAsync, func->name.line, func->name.column, func->name.file);
                        classMembers[classDecl->name.lexeme][func->name.lexeme] = sym;
                    } else if (auto* var = dynamic_cast<VarDecl*>(member.get())) {
                        Symbol sym = Symbol::Variable(var->name.lexeme, var->typeName, var->isMutable, var->isPublic, var->name.line, var->name.column, var->name.file);
                        classMembers[classDecl->name.lexeme][var->name.lexeme] = sym;
                    }
            }
        } else if (auto* enumDecl = dynamic_cast<EnumDecl*>(statements[i].get())) {
            noteEnum(*enumDecl);
            if (!symbolTable.define(Symbol::Class(enumDecl->name.lexeme, enumDecl->name.lexeme, false, enumDecl->name.line, enumDecl->name.column, enumDecl->name.file))) {
                auto existing = symbolTable.resolve(enumDecl->name.lexeme);
                std::string loc = "";
                if (existing) {
                    if (existing->line > 0) {
                        std::filesystem::path p(existing->file.empty() ? "" : existing->file);
                        std::string fileName = p.filename().string();
                        loc = " (previously defined at ";
                        if (!fileName.empty()) {
                            loc += fileName + ":";
                        }
                        loc += std::to_string(existing->line) + ":" + std::to_string(existing->column) + ")";
                    } else if (!existing->file.empty()) {
                        std::filesystem::path p(existing->file);
                        loc = " (previously defined in " + p.filename().string() + ")";
                    }
                }
                error(enumDecl->name, "Enum '" + enumDecl->name.lexeme + "' is already defined." + loc);
            }
            // Also register enum values in first pass
            for (const auto& value : enumDecl->values) {
                std::string fullName = enumDecl->name.lexeme + "." + value.lexeme;
                symbolTable.define(Symbol::Variable(fullName, enumDecl->name.lexeme, false, false, value.line, value.column, value.file));
            }
        }
    }

    // Validate use statement order: use statements must come at the top (after package declaration)
    bool seenNonUseStatement = false;
    for (size_t i = 0; i < statements.size(); ++i) {
        if (!statements[i]) {
            continue;
        }

        // Skip package declarations (and reset non-use statement flag as it implies a new file context)
        if (dynamic_cast<PackageDecl*>(statements[i].get())) {
            seenNonUseStatement = false;
            continue;
        }

        // Check if this is a use statement
        if (auto* useStmt = dynamic_cast<UseStmt*>(statements[i].get())) {
            if (seenNonUseStatement) {
                error(useStmt->moduleName, "'use' statements must appear at the top of the file, after the package declaration and before any other statements.");
            }
        } else {
            // This is not a use statement, mark that we've seen non-use code
            seenNonUseStatement = true;
        }
    }

    // Second pass: Analyze all statements including bodies
    for (size_t i = 0; i < statements.size(); ++i) {
        if (!statements[i]) {
            continue;
        }
        statements[i]->accept(*this);
    }
    return !hadError;
}

void SemanticAnalyzer::error(const std::string& message) {
    if (quietDepth > 0) return;
    std::cerr << "[Error] 0:0: " << message << std::endl; // Fallback
    hadError = true;
}

void SemanticAnalyzer::error(Token token, const std::string& message) {
    if (quietDepth > 0) return;
    std::string location = "[Error] ";
    if (!token.file.empty()) {
        // Extract just the filename from the path for brevity
        std::filesystem::path p(token.file);
        location += p.filename().string() + ":";
    }
    location += std::to_string(token.line) + ":" + std::to_string(token.column) + ": ";
    std::cerr << location << message << std::endl;
    hadError = true;
}

void SemanticAnalyzer::warning(Token token, const std::string& message) {
    if (quietDepth > 0) return;
    std::string location = "[Warning] ";
    if (!token.file.empty()) {
        std::filesystem::path p(token.file);
        location += p.filename().string() + ":";
    }
    location += std::to_string(token.line) + ":" + std::to_string(token.column) + ": ";
    std::cerr << location << message << std::endl;
}

// "Optional<U>" and "U?" name an optional U
static bool optionalInner(const std::string& type, std::string& inner) {
    if (type.rfind("Optional<", 0) == 0 && type.back() == '>') {
        inner = type.substr(9, type.size() - 10);
        return true;
    }
    if (type.size() > 1 && type.back() == '?') {
        inner = type.substr(0, type.size() - 1);
        return true;
    }
    return false;
}

// "u" for a variable, "this.next" for a chain of fields; empty for anything else
static std::string pathOf(Expr* expr) {
    if (auto* group = dynamic_cast<GroupingExpr*>(expr)) return pathOf(group->expression.get());
    if (auto* variable = dynamic_cast<VariableExpr*>(expr)) return variable->name.lexeme;
    if (auto* member = dynamic_cast<BinaryExpr*>(expr); member && member->op.type == TokenType::DOT) {
        auto* name = dynamic_cast<VariableExpr*>(member->right.get());
        std::string owner = pathOf(member->left.get());
        if (name && !owner.empty()) return owner + "." + name->name.lexeme;
    }
    return "";
}

// The optionals that hold a value when `condition` is true (or, with whenTrue false, when
// it is false): `u != None`, `u.isSome()`, `u.hasValue`, and their `&&`, `||`, `!` forms
void SemanticAnalyzer::collectPresence(Expr* condition, bool whenTrue, std::vector<std::string>& paths) {
    if (auto* group = dynamic_cast<GroupingExpr*>(condition)) {
        collectPresence(group->expression.get(), whenTrue, paths);
        return;
    }
    if (auto* unary = dynamic_cast<UnaryExpr*>(condition)) {
        if (unary->op.type == TokenType::BANG || unary->op.type == TokenType::NOT) {
            collectPresence(unary->right.get(), !whenTrue, paths);
        }
        return;
    }
    auto isNone = [](Expr* e) {
        auto* literal = dynamic_cast<LiteralExpr*>(e);
        if (literal && literal->type == TokenType::NONE) return true;
        auto* name = dynamic_cast<VariableExpr*>(e);
        return name && (name->name.lexeme == "nil" || name->name.lexeme == "null");
    };
    if (auto* call = dynamic_cast<CallExpr*>(condition)) {
        // u.isSome() / u.isNone()
        auto* member = dynamic_cast<BinaryExpr*>(call->callee.get());
        auto* method = member && member->op.type == TokenType::DOT ? dynamic_cast<VariableExpr*>(member->right.get()) : nullptr;
        if (method && call->arguments.empty()) {
            std::string path = pathOf(member->left.get());
            if (path.empty()) return;
            if ((method->name.lexeme == "isSome" && whenTrue) || (method->name.lexeme == "isNone" && !whenTrue)) {
                paths.push_back(path);
            }
        }
        return;
    }
    auto* binary = dynamic_cast<BinaryExpr*>(condition);
    if (!binary) return;
    switch (binary->op.type) {
        case TokenType::AND:
            if (whenTrue) {
                collectPresence(binary->left.get(), true, paths);
                collectPresence(binary->right.get(), true, paths);
            }
            break;
        case TokenType::OR:
            if (!whenTrue) {
                collectPresence(binary->left.get(), false, paths);
                collectPresence(binary->right.get(), false, paths);
            }
            break;
        case TokenType::BANG_EQUAL:
        case TokenType::EQUAL_EQUAL: {
            bool presentWhenTrue = binary->op.type == TokenType::BANG_EQUAL;
            if (presentWhenTrue != whenTrue) break;
            Expr* other = isNone(binary->right.get()) ? binary->left.get()
                        : isNone(binary->left.get()) ? binary->right.get() : nullptr;
            std::string path = other ? pathOf(other) : "";
            if (!path.empty()) paths.push_back(path);
            break;
        }
        case TokenType::DOT: {
            // u.hasValue
            auto* field = dynamic_cast<VariableExpr*>(binary->right.get());
            std::string path = pathOf(binary->left.get());
            if (field && field->name.lexeme == "hasValue" && whenTrue && !path.empty()) paths.push_back(path);
            break;
        }
        default:
            break;
    }
}

// Records on the expression whether it stands for the value inside its Optional: its path
// is known to hold a value here, and it is not the receiver of one of Optional's own
// members (x.unwrap() needs the Optional).
void SemanticAnalyzer::noteNarrowed(Expr& expr, const std::string& path) {
    expr.narrowed = !path.empty() && presentOptionals.count(path) > 0 && !optionalReceivers.count(&expr);
}

// A loop body runs again after itself: what it assigns anywhere is not known to hold a
// value at its start, even if it was before the loop. A first, silent pass finds what
// the iteration assigns; the real pass then starts without that knowledge.
void SemanticAnalyzer::visitLoop(const std::function<void()>& visitIteration) {
    auto before = presentOptionals;
    size_t mark = assignedPaths.size();
    quietDepth++;
    visitIteration();
    quietDepth--;
    std::vector<std::string> assigned(assignedPaths.begin() + static_cast<std::ptrdiff_t>(mark), assignedPaths.end());
    assignedPaths.resize(mark);
    presentOptionals = before;
    for (const auto& path : assigned) forgetPresence(path);
    visitIteration();
}

// `path` was assigned: nothing is known about it or about what is reached through it
void SemanticAnalyzer::forgetPresence(const std::string& path) {
    if (path.empty()) return;
    assignedPaths.push_back(path);
    for (auto it = presentOptionals.begin(); it != presentOptionals.end();) {
        if (*it == path || it->rfind(path + ".", 0) == 0) it = presentOptionals.erase(it);
        else ++it;
    }
}

// Visits a branch in which the optionals in `present` hold a value. What was known before
// holds again afterwards, except for what the branch assigned.
void SemanticAnalyzer::visitNarrowed(const std::vector<std::string>& present, const std::function<void()>& visitBranch) {
    auto before = presentOptionals;
    size_t mark = assignedPaths.size();
    presentOptionals.insert(present.begin(), present.end());
    visitBranch();
    presentOptionals = before;
    std::vector<std::string> assigned(assignedPaths.begin() + static_cast<std::ptrdiff_t>(mark), assignedPaths.end());
    assignedPaths.resize(mark);
    for (const auto& path : assigned) forgetPresence(path);
}

// A type whose values are never None: a primitive, or a class, struct or enum of this program
bool SemanticAnalyzer::isNonOptionalType(const std::string& type) {
    if (type == "int" || type == "double" || type == "float" || type == "string" || type == "bool" || type == "char") {
        return true;
    }
    if (type == "Optional" || type == "Result" || type == "Error") return false;
    auto shape = classShapes.find(type);
    if (shape != classShapes.end()) return !shape->second.ambiguous && !shape->second.isInterface;
    return enumVariants.count(type) > 0;
}

void SemanticAnalyzer::errorWithSuggestion(Token token, const std::string& message, const std::string& suggestion) {
    if (quietDepth > 0) return;
    std::string location = "[Error] ";
    if (!token.file.empty()) {
        std::filesystem::path p(token.file);
        location += p.filename().string() + ":";
    }
    location += std::to_string(token.line) + ":" + std::to_string(token.column) + ": ";
    std::cerr << location << message << std::endl;

    // Print suggestion in Rust-style formatting
    std::cerr << "       |" << std::endl;
    std::cerr << "       = help: " << suggestion << std::endl;
    std::cerr << "       |" << std::endl;
    std::cerr << "       = note: GC is disabled in stratos.conf. Use manual memory management syntax." << std::endl;
    std::cerr << "       = see:  https://stratos-lang.org/guide/memory-management" << std::endl;
    hadError = true;
}

void SemanticAnalyzer::checkGCSyntax(Token token, const std::string& className) {
    // If GC is disabled and we're seeing GC-style object construction,
    // emit an error with a helpful suggestion
    if (!memoryConfig.gcEnabled && !memoryConfig.allowManualMemory) {
        std::string message = "GC-style object instantiation is not allowed when GC is disabled.";
        std::string suggestion = "Use 'new' for heap allocation:\n"
                                "              val obj: own<" + className + "> = new " + className + "(...);";
        errorWithSuggestion(token, message, suggestion);
    }
}

// --- Expressions ---

void SemanticAnalyzer::visit(BinaryExpr& expr) {
    if (expr.op.type == TokenType::DOT) {
        static const std::unordered_set<std::string> ownMembers = {
            "isSome", "isNone", "unwrap", "unwrapOr", "hasValue", "value"};
        if (auto* member = dynamic_cast<VariableExpr*>(expr.right.get()); member && ownMembers.count(member->name.lexeme)) {
            optionalReceivers.insert(expr.left.get());
        }
        expr.left->accept(*this);
        noteNarrowed(expr, pathOf(&expr));
        std::string leftType = inferType(expr.left.get());

        // A member of T read through `.` on an Optional<T> that may be None
        if (std::string inner; optionalInner(leftType, inner)) {
            std::string innerBase = inner.substr(0, inner.find('<'));
            if (size_t dot = innerBase.rfind('.'); dot != std::string::npos) innerBase = innerBase.substr(dot + 1);
            static const std::unordered_set<std::string> optionalMembers = {
                "isSome", "isNone", "unwrap", "unwrapOr", "hasValue", "value"};
            auto* member = dynamic_cast<VariableExpr*>(expr.right.get());
            auto members = classMembers.find(innerBase);
            if (member && members != classMembers.end() && members->second.count(member->name.lexeme) &&
                !optionalMembers.count(member->name.lexeme)) {
                std::string path = pathOf(expr.left.get());
                if (path.empty() || !presentOptionals.count(path)) {
                    std::string shown = path.empty() ? "The value" : "'" + path + "'";
                    std::string fix = path.empty() ? "use '?.' to read '" + member->name.lexeme + "'"
                                                   : "use '" + path + "?." + member->name.lexeme + "'";
                    error(member->name, shown + " may be None (its type is '" + leftType + "'): " + fix +
                          ", or check it first (if " + (path.empty() ? "value" : path) + " != None { ... }).");
                }
                return;
            }
        }

        // Helper to strip generics for member lookup: "List<T>" -> "List"
        std::string baseType = leftType;
        size_t paramStart = baseType.find('<');
        if (paramStart != std::string::npos) {
            baseType = baseType.substr(0, paramStart);
        }

        // Strip module prefix for member lookup: "io.Error" -> "Error"
        size_t dotPos = baseType.rfind('.');
        if (dotPos != std::string::npos) {
            baseType = baseType.substr(dotPos + 1);
        }
        
        // Check for member access (method call or property get)
        // If the left type is a class/struct, check if the member exists
        if (baseType == "any") {
            // Allow dynamic member access on 'any' type
            return;
        }

        if (classMembers.find(baseType) != classMembers.end()) {
             if (auto* rightVar = dynamic_cast<VariableExpr*>(expr.right.get())) {
                 std::string methodName = rightVar->name.lexeme;
                 auto& members = classMembers[baseType];
                 
                 if (members.find(methodName) != members.end()) {
                     Symbol methodSym = members[methodName];
                     
                     if (!isMemberAccessible(baseType, methodSym)) {
                         error(rightVar->name, "Member '" + methodName + "' is private and cannot be accessed from outside class '" + leftType + "'.");
                     }
                     if (isUnimplementedMethod(baseType, methodName)) {
                         error(rightVar->name, "'" + baseType + "." + methodName +
                               "' is not implemented: the standard library declares it, but this build of Stratos has no implementation for it.");
                     }
                     return; // Resolved as valid member
                 }
             }
        }
        
        // An enum value named through its module: os.Platform.LINUX
        if (auto* qualified = dynamic_cast<BinaryExpr*>(expr.left.get())) {
            auto* moduleVar = dynamic_cast<VariableExpr*>(qualified->left.get());
            auto* enumVar = dynamic_cast<VariableExpr*>(qualified->right.get());
            auto* valueVar = dynamic_cast<VariableExpr*>(expr.right.get());
            if (qualified->op.type == TokenType::DOT && moduleVar && enumVar && valueVar &&
                std::find(loadedModules.begin(), loadedModules.end(), moduleVar->name.lexeme) != loadedModules.end() &&
                symbolTable.resolve(enumVar->name.lexeme + "." + valueVar->name.lexeme)) {
                return;
            }
        }

        // Check if this is an enum value access (e.g., Color.RED)
        if (auto* leftVar = dynamic_cast<VariableExpr*>(expr.left.get())) {
            if (auto* rightVar = dynamic_cast<VariableExpr*>(expr.right.get())) {
                std::string enumName = leftVar->name.lexeme;
                std::string valueName = rightVar->name.lexeme;
                std::string fullName = enumName + "." + valueName;

                // Check if this is a registered enum value
                if (symbolTable.resolve(fullName)) {
                    // Valid enum value access
                    return;
                }

                // Check for static method calls on Result and Optional types
                if (enumName == "Result" && (valueName == "ok" || valueName == "err")) {
                    // Valid static factory method on Result type
                    return;
                }
                if (enumName == "Optional" && (valueName == "some" || valueName == "none")) {
                    // Valid static factory method on Optional type
                    return;
                }

                // If full name resolution failed, check if the base (left side) is a valid enum/class
                // Only error if the base is actually a class/enum (static access attempt)
                // If it's a variable (instance), we fall through to regular member access handling
                auto resolvedBase = symbolTable.resolve(enumName);
                if (resolvedBase && resolvedBase->kind == SymbolKind::CLASS) {
                    // The enum/class exists, but the member does not
                    error(rightVar->name, "Member '" + valueName + "' not found in enum '" + enumName + "'.");
                    return;
                }
            }
        }
        
        // Check for class field access (e.g. file.name)
        // If the left side type is a known class, we assume the field exists for now
        // (Full field validation would require storing class structure in SymbolTable)
        // std::cerr << "[DEBUG] BinaryExpr DOT: leftType=" << leftType << std::endl;
        auto classSymbol = symbolTable.resolve(leftType);
        if (classSymbol) {
             // std::cerr << "[DEBUG] Resolved leftType to symbol kind=" << static_cast<int>(classSymbol->kind) << std::endl;
        } else {
             // std::cerr << "[DEBUG] Failed to resolve leftType=" << leftType << std::endl;
        }
        
        if (classSymbol && classSymbol->kind == SymbolKind::CLASS) {
            return; // Valid member access on object
        }

        // Allow member access on built-in types (array, string, map, etc.)
        // These have methods implemented natively in the runtime
        if (baseType == "array" || baseType == "Array" || baseType == "string" ||
            baseType == "map" || baseType == "Map" || baseType == "int" ||
            baseType == "float" || baseType == "double" || baseType == "bool" ||
            baseType == "File" || baseType == "Result" || baseType == "Optional" ||
            baseType == "Promise" || baseType == "Channel" || baseType == "Mutex" ||
            baseType == "WaitGroup" || baseType == "WorkerPool" ||
            baseType == "Regex" || baseType == "Match") {
            return; // Built-in type — methods validated at runtime
        }

        // module.function / module.constant: the member must be a known symbol
        if (leftType == "module") {
            expr.right->accept(*this);
            return;
        }

        // Anything else has a type the analyzer could not determine (any, unknown, a generic
        // parameter, an unresolved return type). Member access is checked at runtime; the
        // member name is not a variable and must not be resolved as one.
        return;
    }

    // Default processing for non-dot binary expressions
    expr.left->accept(*this);
    if (expr.op.type == TokenType::AND || expr.op.type == TokenType::OR) {
        // The right side runs only when the left is true (&&) or false (||)
        std::vector<std::string> present;
        collectPresence(expr.left.get(), expr.op.type == TokenType::AND, present);
        visitNarrowed(present, [&] { expr.right->accept(*this); });
    } else {
        // `a |> f(b)` calls f(a, b): the call on the right has one more argument than written
        if (expr.op.type == TokenType::PIPE && dynamic_cast<CallExpr*>(expr.right.get())) pipedArguments = 1;
        expr.right->accept(*this);
        pipedArguments = 0;
    }

    // A name declared with `val` cannot be assigned again
    switch (expr.op.type) {
        case TokenType::EQUAL: case TokenType::PLUS_EQUAL: case TokenType::MINUS_EQUAL:
        case TokenType::STAR_EQUAL: case TokenType::SLASH_EQUAL: case TokenType::PERCENT_EQUAL:
            forgetPresence(pathOf(expr.left.get()));
            if (expr.op.type == TokenType::EQUAL) {
                // None into a variable or field whose type has no None
                auto* none = dynamic_cast<LiteralExpr*>(expr.right.get());
                std::string targetType = none && none->type == TokenType::NONE ? inferType(expr.left.get()) : "";
                if (!targetType.empty() && isNonOptionalType(targetType)) {
                    error(expr.op, "None cannot be assigned to '" + pathOf(expr.left.get()) + "': its type is '" +
                          targetType + "'. Declare it as '" + targetType + "?' to allow None.");
                }
            }
            if (auto* target = dynamic_cast<VariableExpr*>(expr.left.get())) {
                auto symbol = symbolTable.resolve(target->name.lexeme);
                if (symbol && symbol->kind == SymbolKind::VARIABLE && symbol->isVal) {
                    error(target->name, "Cannot assign to '" + target->name.lexeme +
                          "': it is declared with 'val'. Declare it with 'var' to change it.");
                }
            }
            break;
        default:
            break;
    }

    // Operand type checking. Only operands whose type is known for certain take part;
    // anything dynamic (any, unknown, generics, call results) is left to the runtime.
    std::string lhsType = certainType(expr.left.get());
    std::string rhsType = certainType(expr.right.get());
    auto isNumeric = [](const std::string& t) { return t == "int" || t == "double" || t == "float"; };
    auto reject = [&](const std::string& operandType) {
        error(expr.op, "Operator '" + expr.op.lexeme + "' cannot be applied to an operand of type '" + operandType + "'.");
    };

    switch (expr.op.type) {
        case TokenType::MINUS:
        case TokenType::STAR:
        case TokenType::SLASH:
        case TokenType::PERCENT:
        case TokenType::MINUS_EQUAL:
        case TokenType::STAR_EQUAL:
        case TokenType::SLASH_EQUAL:
            // Arithmetic needs numbers on both sides
            if (!lhsType.empty() && !isNumeric(lhsType)) reject(lhsType);
            else if (!rhsType.empty() && !isNumeric(rhsType)) reject(rhsType);
            break;
        case TokenType::PLUS:
            // number + number, or concatenation when either side is a string
            // (an operand of unknown type may turn out to be a string, so both must be known)
            if (lhsType.empty() || rhsType.empty()) break;
            if (lhsType == "string" || rhsType == "string") break;
            if (lhsType == "bool") reject(lhsType);
            else if (rhsType == "bool") reject(rhsType);
            break;
        case TokenType::LESS:
        case TokenType::LESS_EQUAL:
        case TokenType::GREATER:
        case TokenType::GREATER_EQUAL:
            if (lhsType == "bool") reject(lhsType);
            else if (rhsType == "bool") reject(rhsType);
            else if (!lhsType.empty() && !rhsType.empty() &&
                     (lhsType == "string") != (rhsType == "string")) {
                error(expr.op, "Cannot compare '" + lhsType + "' with '" + rhsType + "' using '" + expr.op.lexeme + "'.");
            }
            break;
        default:
            break;
    }
}

// --- Declaration checks ---

// std functions and methods declared without a body that the interpreter implements
// itself are listed in std/NATIVE_IN_INTERPRETER, one `module.function` or
// `module.Class.method` per line. The list is looked for above the module's file: a
// module that has it is a std module and is judged by it. A module without it is the
// program's own (nothing but NativeRegistry can provide its bodiless functions), unless
// it sits in a directory named std: an std copied without the list is not judged.
void SemanticAnalyzer::loadImplementedList(const std::string& moduleFile, const std::string& module) {
    std::filesystem::path folder = std::filesystem::path(moduleFile).parent_path();
    for (int level = 0; level < 4 && !folder.empty(); ++level, folder = folder.parent_path()) {
        std::ifstream list(folder / "NATIVE_IN_INTERPRETER");
        if (!list.is_open()) {
            if (folder == folder.parent_path()) break;
            continue;
        }
        listedModules.insert(module);
        if (implementedListLoaded) return;
        std::string line;
        while (std::getline(list, line)) {
            size_t hash = line.find('#');
            if (hash != std::string::npos) line = line.substr(0, hash);
            size_t start = line.find_first_not_of(" \t\r");
            if (start == std::string::npos) continue;
            size_t end = line.find_last_not_of(" \t\r");
            implementedInInterpreter.insert(line.substr(start, end - start + 1));
        }
        implementedListLoaded = true;
        return;
    }
    for (const auto& part : std::filesystem::path(moduleFile).parent_path()) {
        if (part == "std") unjudgedModules.insert(module);
    }
}

// A bodiless method of a std class that nothing implements.
bool SemanticAnalyzer::isUnimplementedMethod(const std::string& className, const std::string& method) {
    auto module = stdClassModules.find(className);
    if (module == stdClassModules.end() || !listedModules.count(module->second)) return false;
    auto shape = classShapes.find(className);
    if (shape == classShapes.end() || shape->second.ambiguous || shape->second.isInterface) return false;
    const auto& required = shape->second.required;
    if (std::find(required.begin(), required.end(), method) == required.end()) return false;
    return !implementedInInterpreter.count(module->second + "." + className + "." + method);
}

// Remembers a module function that is declared without a body: C++ has to provide it.
SemanticAnalyzer::CallShape SemanticAnalyzer::callShapeOf(const FunctionDecl& decl) {
    CallShape shape;
    for (const auto& param : decl.parameters) {
        shape.paramNames.push_back(param.name.lexeme);
        shape.paramTypes.push_back(param.type);
        if (param.isVariadic) shape.isVariadic = true;
        else if (!param.defaultValue) shape.requiredParams = shape.paramNames.size();
    }
    return shape;
}

// The parameters of a method, looked up through the parent classes; nullptr when the
// class is not known for certain or has no such method
const SemanticAnalyzer::CallShape* SemanticAnalyzer::methodCallShape(const std::string& className,
                                                                    const std::string& method) {
    std::string current = className;
    for (int depth = 0; depth < 32 && !current.empty(); ++depth) {
        auto shape = classShapes.find(current);
        if (shape == classShapes.end() || shape->second.ambiguous) return nullptr;
        auto found = shape->second.calls.find(method);
        if (found != shape->second.calls.end()) return found->second.certain ? &found->second : nullptr;
        current = shape->second.superclass;
    }
    return nullptr;
}

// A call must supply every parameter that has no default and nothing more, name only
// parameters that exist, and pass values whose primitive type is certain to parameters
// of a fitting primitive type (int, double and float interchange).
void SemanticAnalyzer::checkCall(const Token& at, const std::string& kind, const std::string& name,
                                 const CallShape& shape, CallExpr& expr, size_t piped) {
    if (!shape.certain) return;
    for (const auto& argument : expr.arguments) {
        auto* spread = dynamic_cast<UnaryExpr*>(argument.get());
        if (spread && spread->op.type == TokenType::DOT_DOT_DOT) return; // `...values`: counted at run time
    }
    size_t positional = piped;
    std::unordered_set<std::string> named;
    for (size_t i = 0; i < expr.arguments.size(); ++i) {
        const std::string argName = i < expr.argNames.size() ? expr.argNames[i] : "";
        if (argName.empty()) {
            positional++;
        } else if (std::find(shape.paramNames.begin(), shape.paramNames.end(), argName) == shape.paramNames.end()) {
            error(at, "'" + name + "' has no parameter named '" + argName + "'.");
        } else {
            named.insert(argName);
        }
    }
    size_t limit = shape.paramNames.size();
    if (!shape.isVariadic && positional > limit) {
        error(at, "'" + name + "' takes " + (shape.requiredParams < limit ? "at most " : "") +
                  (limit == 0 ? "no" : std::to_string(limit)) + (limit == 1 ? " argument" : " arguments") +
                  ", found " + std::to_string(positional) + ".");
    }
    for (size_t i = positional; i < shape.requiredParams; ++i) {
        if (!named.count(shape.paramNames[i])) {
            error(at, "Missing argument for parameter '" + shape.paramNames[i] + "' of " + kind + " " + name + ".");
            break;
        }
    }
    if (!expr.argNames.empty() || piped > 0) return;
    auto isNumeric = [](const std::string& t) { return t == "int" || t == "double" || t == "float"; };
    for (size_t i = 0; i < expr.arguments.size() && i < shape.paramTypes.size(); ++i) {
        if (shape.isVariadic && i + 1 >= shape.paramTypes.size()) break;
        const std::string& expected = shape.paramTypes[i];
        std::string actual = certainType(expr.arguments[i].get());
        if (actual.empty() || !(expected == "string" || expected == "bool" || isNumeric(expected))) continue;
        if (expected != actual && !(isNumeric(expected) && isNumeric(actual))) {
            error(at, "Argument " + std::to_string(i + 1) + " of '" + name + "' must be of type '" + expected +
                      "', found '" + actual + "'.");
        }
    }
}

void SemanticAnalyzer::noteModuleFunction(const std::string& modulePath, FunctionDecl& decl) {
    std::string module = modulePath.substr(modulePath.rfind('/') + 1);
    {
        // Two declarations of one name in a module (a declaration and its implementation,
        // or overloads by arity): only what they agree on is certain
        // A declaration without a body is implemented natively, and the native decides what
        // it takes (io.printf takes any number of values): only written functions are checked
        CallShape shape = callShapeOf(decl);
        if (!decl.body) shape.certain = false;
        auto& known = moduleCallShapes[module];
        auto existing = known.find(decl.name.lexeme);
        if (existing == known.end()) {
            known[decl.name.lexeme] = shape;
        } else if (existing->second.paramNames != shape.paramNames ||
                   existing->second.requiredParams != shape.requiredParams) {
            existing->second.certain = false;
        }
    }
    if (!decl.isPublic) privateModuleFunctions[module].insert(decl.name.lexeme);
    if (decl.body) declaredWithBody[module].insert(decl.name.lexeme);
    else declaredWithoutBody[module].insert(decl.name.lexeme);
}

// True if `module.function` is only a declaration: no body in the module's source, no
// native registered for it and not handled by the interpreter. A call would do nothing.
bool SemanticAnalyzer::isUnimplemented(const std::string& module, const std::string& function) {
    return !missingBehind(module, function).empty();
}

// The name of the function without an implementation that a call to module.function
// ends in: the function itself when it is declared without a body and nothing provides
// it, or one that its body calls by its bare name (a wrapper). "" if all is there.
std::string SemanticAnalyzer::missingBehind(const std::string& module, const std::string& function) {
    if (unjudgedModules.count(module)) return "";
    auto declared = declaredWithoutBody.find(module);
    auto bodies = declaredWithBody.find(module);
    std::vector<std::string> pending = {function};
    std::unordered_set<std::string> seen;
    while (!pending.empty()) {
        std::string name = pending.back();
        pending.pop_back();
        if (!seen.insert(name).second) continue;
        if (bodies != declaredWithBody.end() && bodies->second.count(name)) {
            auto calls = moduleCalls.find(module + "." + name);
            if (calls != moduleCalls.end()) pending.insert(pending.end(), calls->second.begin(), calls->second.end());
            continue;
        }
        if (declared == declaredWithoutBody.end() || !declared->second.count(name)) continue;
        if (NativeRegistry::getInstance().isNative(module, name)) continue;
        if (!implementedInInterpreter.count(module + "." + name)) return name;
    }
    return "";
}

// Fields and methods without `pub` are private to their class. Public regardless: the
// members of built-in types, of structs and of interfaces, and a method that implements
// one an interface of the class requires (it is callable through the interface anyway).
bool SemanticAnalyzer::isMemberAccessible(const std::string& className, const Symbol& member) {
    static const std::unordered_set<std::string> builtins = {
        "string", "Array", "array", "map", "Map", "File", "Result", "Optional",
        "WaitGroup", "Mutex", "Channel", "WorkerPool"};
    if (member.isPublic || builtins.count(className) || currentClassName == className) return true;
    auto shape = classShapes.find(className);
    if (shape == classShapes.end() || shape->second.ambiguous) return false;
    if (shape->second.isInterface || shape->second.isStruct) return true;
    if (member.kind != SymbolKind::FUNCTION) return false;
    // Required by an interface among the class's ancestors?
    std::vector<std::string> pending = shape->second.parents;
    for (size_t i = 0; i < pending.size() && i < 64; ++i) {
        auto parent = classShapes.find(pending[i]);
        if (parent == classShapes.end()) continue;
        if (parent->second.isInterface) {
            const auto& required = parent->second.required;
            if (std::find(required.begin(), required.end(), member.name) != required.end()) return true;
            const auto& given = parent->second.implemented;
            if (std::find(given.begin(), given.end(), member.name) != given.end()) return true;
        }
        pending.insert(pending.end(), parent->second.parents.begin(), parent->second.parents.end());
    }
    return false;
}

bool SemanticAnalyzer::noteFunctionBody(FunctionDecl& decl) {
    if (!decl.body) return true;
    return functionBodies.insert(decl.name.file + "\n" + decl.name.lexeme).second;
}

void SemanticAnalyzer::noteClassShape(ClassDecl& decl) {
    ClassShape shape;
    shape.isStruct = decl.isStruct;
    shape.isInterface = decl.isInterface;
    if (decl.superclass) shape.superclass = decl.superclass->name.lexeme;
    if (decl.superclass) shape.parents.push_back(decl.superclass->name.lexeme);
    for (const auto& name : decl.interfaces) shape.parents.push_back(name.lexeme);
    for (const auto& member : decl.methods) {
        if (auto* field = dynamic_cast<VarDecl*>(member.get())) {
            shape.fields.push_back(field->name.lexeme);
        } else if (auto* method = dynamic_cast<FunctionDecl*>(member.get())) {
            (method->body ? shape.implemented : shape.required).push_back(method->name.lexeme);
            std::string types, shown = "fn " + method->name.lexeme + "(";
            for (const auto& param : method->parameters) {
                types += (types.empty() ? "" : ",") + param.type;
                shown += (shown.back() == '(' ? "" : ", ") + param.name.lexeme + ": " + param.type;
            }
            std::string returns = method->returnType.empty() ? "void" : method->returnType;
            shape.signatures[method->name.lexeme] = {types + "->" + returns, shown + ") " + returns};
            CallShape call = callShapeOf(*method);
            auto earlier = shape.calls.find(method->name.lexeme);
            if (earlier != shape.calls.end()) call.certain = false; // declared twice in the class
            if (!method->body && !decl.isInterface) call.certain = false; // a native decides what it takes
            shape.calls[method->name.lexeme] = call;
        }
    }
    auto existing = classShapes.find(decl.name.lexeme);
    if (existing != classShapes.end() &&
        (existing->second.fields != shape.fields || existing->second.isStruct != shape.isStruct ||
         existing->second.required != shape.required)) {
        // The same name declared differently in two modules: nothing certain can be said
        existing->second.ambiguous = true;
        return;
    }
    classShapes[decl.name.lexeme] = std::move(shape);
}

// True if `typeName` (as written in an annotation) names types that exist. Only names
// that start with a capital letter are judged: a class, struct, enum, interface or
// alias that was never declared. Generic parameters (T, K, V, TKey, ...) pass.
bool SemanticAnalyzer::isKnownTypeName(const std::string& typeName) {
    static const std::unordered_set<std::string> builtins = {
        "Array", "Map", "List", "Set", "Queue", "Stack", "Optional", "Option", "Result", "Future",
        "Promise", "Channel", "Function", "Error", "Exception", "Pair", "Tuple", "Any", "Self",
        "WaitGroup", "Mutex", "WorkerPool", "File", "Duration", "Regex", "Match", "String", "Int",
        "Float", "Double", "Bool", "Char", "Void", "Unit", "None", "Some", "Ok", "Err", "Object",
        "Type", "Iterator", "Iterable", "Callable", "Task", "Timer", "Time", "Date", "Bytes", "Buffer"};
    // Split into identifiers; everything else (<, >, ?, [, ], commas, fn(...)) separates them
    size_t i = 0;
    while (i < typeName.size()) {
        if (!(std::isalpha(static_cast<unsigned char>(typeName[i])) || typeName[i] == '_')) { ++i; continue; }
        size_t start = i;
        while (i < typeName.size() && (std::isalnum(static_cast<unsigned char>(typeName[i])) || typeName[i] == '_')) ++i;
        std::string name = typeName.substr(start, i - start);
        bool qualified = (start > 0 && typeName[start - 1] == '.') || (i < typeName.size() && typeName[i] == '.');
        if (qualified || !std::isupper(static_cast<unsigned char>(name[0]))) continue;
        if (builtins.count(name) || classMembers.count(name) || classShapes.count(name)) continue;
        if (symbolTable.resolve(name)) continue;
        // Generic parameters: T, K, V, E, T1, TKey, TResult, or all capitals (IN, OUT)
        bool allCaps = true;
        for (char c : name) allCaps = allCaps && (std::isupper(static_cast<unsigned char>(c)) || std::isdigit(static_cast<unsigned char>(c)));
        if (name.size() <= 2 || allCaps) continue;
        if (name[0] == 'T' && name.size() > 1 && std::isupper(static_cast<unsigned char>(name[1]))) continue;
        return false;
    }
    return true;
}

void SemanticAnalyzer::checkTypeName(const Token& at, const std::string& typeName) {
    if (typeName.empty() || isKnownTypeName(typeName)) return;
    error(at, "Unknown type '" + typeName + "': no class, struct, enum, interface or type alias with that name is declared.");
}

void SemanticAnalyzer::noteEnum(EnumDecl& decl) {
    auto& variants = enumVariants[decl.name.lexeme];
    variants.clear();
    for (const auto& value : decl.values) variants.insert(value.lexeme);
}

// True if a `break` in `stmt` would leave the loop that directly contains it.
bool SemanticAnalyzer::breaksOut(Stmt* stmt) {
    if (!stmt) return false;
    if (dynamic_cast<BreakStmt*>(stmt)) return true;
    if (auto* block = dynamic_cast<BlockStmt*>(stmt)) {
        for (const auto& inner : block->statements) {
            if (breaksOut(inner.get())) return true;
        }
        return false;
    }
    if (auto* branch = dynamic_cast<IfStmt*>(stmt)) {
        return breaksOut(branch->thenBranch.get()) || breaksOut(branch->elseBranch.get());
    }
    if (auto* attempt = dynamic_cast<TryStmt*>(stmt)) {
        if (breaksOut(attempt->tryBlock.get()) || breaksOut(attempt->finallyBlock.get())) return true;
        for (const auto& clause : attempt->catches) {
            if (breaksOut(clause.block.get())) return true;
        }
        return false;
    }
    if (auto* expression = dynamic_cast<ExpressionStmt*>(stmt)) {
        if (auto* when = dynamic_cast<WhenExpr*>(expression->expression.get())) {
            for (const auto& c : when->cases) {
                if (breaksOut(c.body.get())) return true;
            }
        }
    }
    return false; // Inner loops keep their own breaks
}

// A `when` used as a value whose cases name enum variants, Some/None or Ok/Err must cover
// all of them or have an `else`: otherwise it has no value for the case left out.
void SemanticAnalyzer::checkWhenCoverage(WhenExpr& when) {
    if (whenIsExhaustive(when)) return;
    std::unordered_set<std::string> heads;
    std::string enumName;
    Token at;
    bool located = false;
    for (const auto& c : when.cases) {
        for (const auto& condition : c.conditions) {
            Expr* pattern = condition.get();
            if (auto* call = dynamic_cast<CallExpr*>(pattern)) pattern = call->callee.get();
            if (auto* name = dynamic_cast<VariableExpr*>(pattern)) {
                if (!located) { at = name->name; located = true; }
                if (!c.guard) heads.insert(name->name.lexeme);
            } else if (auto* literal = dynamic_cast<LiteralExpr*>(pattern)) {
                if (literal->type == TokenType::NONE && !c.guard) heads.insert("None");
            } else if (auto* member = dynamic_cast<BinaryExpr*>(pattern)) {
                auto* owner = dynamic_cast<VariableExpr*>(member->left.get());
                auto* variant = dynamic_cast<VariableExpr*>(member->right.get());
                if (member->op.type == TokenType::DOT && owner && variant && enumVariants.count(owner->name.lexeme) &&
                    enumVariants[owner->name.lexeme].count(variant->name.lexeme)) {
                    if (enumName.empty()) enumName = owner->name.lexeme;
                    if (!located) { at = owner->name; located = true; }
                    if (!c.guard && owner->name.lexeme == enumName) heads.insert(variant->name.lexeme);
                }
            }
        }
    }
    std::vector<std::string> missing;
    if (!enumName.empty()) {
        for (const auto& variant : enumVariants[enumName]) {
            if (!heads.count(variant)) missing.push_back(enumName + "." + variant);
        }
        std::sort(missing.begin(), missing.end());
    } else if (heads.count("Some") || heads.count("None")) {
        if (!heads.count("Some")) missing.push_back("Some(...)");
        if (!heads.count("None")) missing.push_back("None");
    } else if (heads.count("Ok") || heads.count("Err")) {
        if (!heads.count("Ok")) missing.push_back("Ok(...)");
        if (!heads.count("Err")) missing.push_back("Err(...)");
    }
    if (missing.empty()) {
        // Numbers, strings, ranges, types: no list of cases covers every value, so only an
        // `else` gives the `when` a value for what is left
        if (enumName.empty() && when.keyword.type == TokenType::WHEN) {
            error(when.keyword, "This 'when' is used as a value but has no 'else': its cases cannot cover "
                                "every value of the subject. Add an 'else' case.");
        }
        return;
    }
    if (!located) return;
    std::string list;
    for (const auto& name : missing) list += (list.empty() ? "" : ", ") + name;
    error(at, "This 'when' is used as a value but does not cover every case: " + list +
              " is missing. Add the missing case or an 'else'.");
}

// True if some case of the `when` always matches: it has an `else`, or its unguarded
// patterns cover Some/None, Ok/Err, true/false or every variant of one enum.
bool SemanticAnalyzer::whenIsExhaustive(WhenExpr& when) {
    std::unordered_set<std::string> heads;      // Some, None, Ok, Err, true, false, variant names
    std::unordered_set<std::string> qualifiers; // E in `E.Variant`
    for (const auto& c : when.cases) {
        if (c.isElse) return true;
        if (c.guard) continue;
        for (const auto& condition : c.conditions) {
            Expr* pattern = condition.get();
            if (auto* call = dynamic_cast<CallExpr*>(pattern)) pattern = call->callee.get(); // Some(x), E.V(a, b)
            if (auto* name = dynamic_cast<VariableExpr*>(pattern)) {
                if (name->name.lexeme == "_") return true;
                heads.insert(name->name.lexeme);
            } else if (auto* literal = dynamic_cast<LiteralExpr*>(pattern)) {
                if (literal->type == TokenType::TRUE) heads.insert("true");
                if (literal->type == TokenType::FALSE) heads.insert("false");
                if (literal->type == TokenType::NONE) heads.insert("None");
            } else if (auto* member = dynamic_cast<BinaryExpr*>(pattern)) {
                auto* owner = dynamic_cast<VariableExpr*>(member->left.get());
                auto* variant = dynamic_cast<VariableExpr*>(member->right.get());
                if (member->op.type == TokenType::DOT && owner && variant) {
                    qualifiers.insert(owner->name.lexeme);
                    heads.insert(variant->name.lexeme);
                }
            }
        }
    }
    if (heads.count("Some") && heads.count("None")) return true;
    if (heads.count("Ok") && heads.count("Err")) return true;
    if (heads.count("true") && heads.count("false")) return true;
    for (const auto& [enumName, variants] : enumVariants) {
        if (variants.empty()) continue;
        if (!qualifiers.empty() && !qualifiers.count(enumName)) continue;
        bool all = true;
        for (const auto& variant : variants) all = all && heads.count(variant);
        if (all) return true;
    }
    return false;
}

// True if control cannot run off the end of `stmt`: every path returns, throws or
// loops forever. Errs on the side of "returns" for constructs it cannot judge.
// Like definitelyReturns, and `break` / `continue` count too: control never reaches
// what follows the statement
bool SemanticAnalyzer::definitelyLeaves(Stmt* stmt) {
    if (!stmt) return false;
    if (dynamic_cast<BreakStmt*>(stmt) || dynamic_cast<ContinueStmt*>(stmt)) return true;
    if (auto* block = dynamic_cast<BlockStmt*>(stmt)) {
        for (const auto& inner : block->statements) {
            if (definitelyLeaves(inner.get())) return true;
        }
        return false;
    }
    if (auto* branch = dynamic_cast<IfStmt*>(stmt)) {
        return branch->elseBranch && definitelyLeaves(branch->thenBranch.get()) &&
               definitelyLeaves(branch->elseBranch.get());
    }
    return definitelyReturns(stmt);
}

bool SemanticAnalyzer::definitelyReturns(Stmt* stmt) {
    if (!stmt) return false;
    if (dynamic_cast<ReturnStmt*>(stmt)) return true;
    if (auto* block = dynamic_cast<BlockStmt*>(stmt)) {
        for (const auto& inner : block->statements) {
            if (definitelyReturns(inner.get())) return true;
        }
        return false;
    }
    if (auto* branch = dynamic_cast<IfStmt*>(stmt)) {
        return branch->elseBranch && definitelyReturns(branch->thenBranch.get()) &&
               definitelyReturns(branch->elseBranch.get());
    }
    if (auto* loop = dynamic_cast<WhileStmt*>(stmt)) {
        // `loop { ... }` / `while true { ... }` only ends by return (or break, which
        // is not followed here: the function is given the benefit of the doubt)
        auto* literal = dynamic_cast<LiteralExpr*>(loop->condition.get());
        return literal && literal->type == TokenType::TRUE && !breaksOut(loop->body.get());
    }
    if (auto* attempt = dynamic_cast<TryStmt*>(stmt)) {
        if (definitelyReturns(attempt->finallyBlock.get())) return true;
        if (!definitelyReturns(attempt->tryBlock.get())) return false;
        for (const auto& clause : attempt->catches) {
            if (!definitelyReturns(clause.block.get())) return false;
        }
        return true;
    }
    if (auto* expression = dynamic_cast<ExpressionStmt*>(stmt)) {
        if (dynamic_cast<ThrowExpr*>(expression->expression.get())) return true;
        if (auto* call = dynamic_cast<CallExpr*>(expression->expression.get())) {
            if (auto* callee = dynamic_cast<VariableExpr*>(call->callee.get())) {
                const std::string& name = callee->name.lexeme;
                return name == "panic" || name == "exit";
            }
            if (auto* member = dynamic_cast<BinaryExpr*>(call->callee.get())) {
                auto* name = dynamic_cast<VariableExpr*>(member->right.get());
                return name && (name->name.lexeme == "exit" || name->name.lexeme == "panic");
            }
            return false;
        }
        if (auto* when = dynamic_cast<WhenExpr*>(expression->expression.get())) {
            for (const auto& c : when->cases) {
                if (!definitelyReturns(c.body.get())) return false;
            }
            return whenIsExhaustive(*when);
        }
        return false;
    }
    return false;
}

std::string SemanticAnalyzer::certainType(Expr* expr) {
    auto known = [](const std::string& t) {
        return t == "int" || t == "double" || t == "float" || t == "string" || t == "bool";
    };
    if (auto* literal = dynamic_cast<LiteralExpr*>(expr)) {
        if (literal->type == TokenType::NUMBER) {
            return isFloatLiteral(literal->value) ? "double" : "int";
        }
        if (literal->type == TokenType::STRING) return "string";
        if (literal->type == TokenType::TRUE || literal->type == TokenType::FALSE) return "bool";
        return "";
    }
    if (dynamic_cast<InterpolatedStringExpr*>(expr)) return "string";
    if (auto* group = dynamic_cast<GroupingExpr*>(expr)) return certainType(group->expression.get());
    if (auto* var = dynamic_cast<VariableExpr*>(expr)) {
        auto symbol = symbolTable.resolve(var->name.lexeme);
        if (symbol && symbol->kind == SymbolKind::VARIABLE && known(symbol->type)) return symbol->type;
        return "";
    }
    return "";
}

// A value given where an Optional or a Result is declared (`int?`, `Optional<int>`,
// `Result<int, string>`): Some(...), Ok(...) and Err(...) must be the right wrapper, and a
// payload whose primitive type is certain must be the declared one. `where` finishes the
// sentence: "the function is declared to return", "'x' is declared as".
void SemanticAnalyzer::checkWrappedValue(const Token& at, const std::string& declared, Expr* value,
                                         const std::string& where) {
    if (!value || declared.empty()) return;
    auto isNumeric = [](const std::string& t) { return t == "int" || t == "double" || t == "float"; };
    auto primitive = [&](const std::string& t) { return t == "string" || t == "bool" || isNumeric(t); };
    auto trimmed = [](std::string text) {
        while (!text.empty() && text.front() == ' ') text.erase(0, 1);
        while (!text.empty() && text.back() == ' ') text.pop_back();
        return text;
    };
    bool isOptional = false, isResult = false;
    std::string okType, errType;
    if (declared.back() == '?') {
        isOptional = true;
        okType = declared.substr(0, declared.size() - 1);
    } else if ((declared.rfind("Optional<", 0) == 0 || declared.rfind("Option<", 0) == 0) && declared.back() == '>') {
        isOptional = true;
        size_t open = declared.find('<');
        okType = trimmed(declared.substr(open + 1, declared.size() - open - 2));
    } else if (declared.rfind("Result<", 0) == 0 && declared.back() == '>') {
        isResult = true;
        std::string inside = declared.substr(7, declared.size() - 8);
        int depth = 0;
        size_t comma = std::string::npos;
        for (size_t i = 0; i < inside.size(); ++i) {
            if (inside[i] == '<') depth++;
            else if (inside[i] == '>') depth--;
            else if (inside[i] == ',' && depth == 0) { comma = i; break; }
        }
        okType = trimmed(comma == std::string::npos ? inside : inside.substr(0, comma));
        if (comma != std::string::npos) errType = trimmed(inside.substr(comma + 1));
    } else {
        return;
    }
    auto mismatch = [&](const std::string& expected, const std::string& actual) {
        return primitive(expected) && !actual.empty() && expected != actual && !(isNumeric(expected) && isNumeric(actual));
    };

    auto* call = dynamic_cast<CallExpr*>(value);
    auto* wrapper = call ? dynamic_cast<VariableExpr*>(call->callee.get()) : nullptr;
    const std::string name = wrapper ? wrapper->name.lexeme : "";
    if (name == "Some" || name == "Ok" || name == "Err") {
        if (isOptional && name != "Some") {
            error(at, name + "(...) is a Result, but " + where + " '" + declared + "': use Some(...) or None.");
            return;
        }
        if (isResult && name == "Some") {
            error(at, "Some(...) is an Optional, but " + where + " '" + declared + "': use Ok(...) or Err(...).");
            return;
        }
        if (call->arguments.size() != 1) return;
        const std::string& expected = name == "Err" ? errType : okType;
        std::string actual = certainType(call->arguments[0].get());
        if (mismatch(expected, actual)) {
            error(at, name + "(...) holds a value of type '" + actual + "', but " + where + " '" + declared +
                      "': " + name + " must hold a value of type '" + expected + "'.");
        }
        return;
    }
    // A plain value where an Optional is declared stands for Some(value)
    if (isOptional) {
        std::string actual = certainType(value);
        if (mismatch(okType, actual)) {
            error(at, "A value of type '" + actual + "' is given, but " + where + " '" + declared + "'.");
        }
    }
}

void SemanticAnalyzer::visit(UnaryExpr& expr) {
    expr.right->accept(*this);
}

void SemanticAnalyzer::visit(LiteralExpr& expr) {
    // Literals are self-contained
}

void SemanticAnalyzer::visit(VariableExpr& expr) {
    // `super` is resolved at runtime against the enclosing class
    if (expr.name.type == TokenType::SUPER) {
        if (currentClassName.empty()) error(expr.name, "'super' can only be used inside a class.");
        return;
    }
    // 1. Resolution: Variable must exist
    if (!symbolTable.resolve(expr.name.lexeme)) {
        error(expr.name, "Undefined variable '" + expr.name.lexeme + "'.");
    }
    noteNarrowed(expr, expr.name.lexeme);
}

void SemanticAnalyzer::visit(CallExpr& expr) {
    size_t piped = pipedArguments;
    pipedArguments = 0;
    // The receiver of a method call: the value inside a narrowed Optional, unless the
    // method is one of Optional's own. Decided here because not every path below visits it.
    if (auto* access = dynamic_cast<BinaryExpr*>(expr.callee.get()); access && access->op.type == TokenType::DOT) {
        static const std::unordered_set<std::string> ownMethods = {"isSome", "isNone", "unwrap", "unwrapOr"};
        auto* method = dynamic_cast<VariableExpr*>(access->right.get());
        if (method && ownMethods.count(method->name.lexeme)) optionalReceivers.insert(access->left.get());
        noteNarrowed(*access->left, pathOf(access->left.get()));
    }
    // Inside a std function: remember the functions of its module it calls by bare name
    if (!loadingModule.empty() && !currentFunctionName.empty()) {
        if (auto* callee = dynamic_cast<VariableExpr*>(expr.callee.get())) {
            moduleCalls[loadingModule + "." + currentFunctionName].insert(callee->name.lexeme);
        }
    }
    // Check if this is a module function call (e.g., math.sqrt())
    if (auto* binExpr = dynamic_cast<BinaryExpr*>(expr.callee.get())) {
        if (binExpr->op.type == TokenType::DOT) {
            if (auto* leftVar = dynamic_cast<VariableExpr*>(binExpr->left.get())) {
                if (auto* rightVar = dynamic_cast<VariableExpr*>(binExpr->right.get())) {
                    std::string moduleName = leftVar->name.lexeme;
                    std::string functionName = rightVar->name.lexeme;

                    if (auto hidden = privateModuleFunctions.find(moduleName);
                        hidden != privateModuleFunctions.end() && hidden->second.count(functionName) &&
                        loadingModule != moduleName) {
                        auto holder = symbolTable.resolve(moduleName);
                        if (!holder || holder->type == "module") {
                            error(rightVar->name, "'" + functionName + "' is private to package '" + moduleName +
                                  "' and cannot be called from another package.");
                        }
                    }
                    if (std::string missing = missingBehind(moduleName, functionName); !missing.empty()) {
                        auto holder = symbolTable.resolve(moduleName);
                        if (!holder || holder->type == "module") {
                            std::string via = missing == functionName ? "" : " (it calls '" + moduleName + "." + missing + "')";
                            std::string why = listedModules.count(moduleName)
                                ? ": the standard library declares it, but this build of Stratos has no implementation for it."
                                : ": '" + missing + "' is declared without a body and nothing provides it.";
                            error(rightVar->name, "'" + moduleName + "." + functionName + "' is not implemented" + via + why);
                        }
                    }

                    // Check if this is a native function call via NativeRegistry
                    auto& registry = NativeRegistry::getInstance();
                    if (registry.isNative(moduleName, functionName)) {
                        // Check if the module was imported
                        bool isImported = std::find(loadedModules.begin(), loadedModules.end(), moduleName) != loadedModules.end();

                        if (!isImported) {
                            error(leftVar->name, "Module '" + moduleName + "' is not imported. Add 'use " + moduleName + ";' at the top of the file.");
                            return;
                        }
                        // Check if we have type signature for this function
                        if (registry.hasSignature(moduleName, functionName)) {
                            auto signature = registry.getSignature(moduleName, functionName);

                            // Check argument count
                            if (expr.arguments.size() != signature.paramTypes.size()) {
                                error(rightVar->name, "Function '" + functionName + "' expects " +
                                     std::to_string(signature.paramTypes.size()) + " arguments, got " +
                                     std::to_string(expr.arguments.size()));
                                return;
                            }

                            // Check argument types
                            for (size_t i = 0; i < expr.arguments.size(); i++) {
                                // Visit the argument first to perform semantic analysis (e.g., for lambdas)
                                expr.arguments[i]->accept(*this);

                                std::string argType = inferType(expr.arguments[i].get());
                                std::string expectedType = signature.paramTypes[i];

                                // Allow any type if expectedType is "any", or if argType is unknown
                                bool typesMatch = (argType == expectedType) || (argType == "unknown") || (expectedType == "any");

                                // Dynamically typed arguments are checked at runtime: `any`, optional
                                // suffixes, and unresolved generic parameters (T, E, K, V, V?) carry no
                                // static information to reject on.
                                if (!typesMatch) {
                                    std::string bare = argType;
                                    if (!bare.empty() && bare.back() == '?') bare.pop_back();
                                    bool genericParam = bare.size() == 1 && std::isupper(static_cast<unsigned char>(bare[0]));
                                    if (bare == "any" || bare.empty() || genericParam || bare == expectedType) {
                                        typesMatch = true;
                                    }
                                    // Numeric widening: an int (or float) argument is accepted for a double parameter
                                    if (expectedType == "double" && (bare == "int" || bare == "float")) {
                                        typesMatch = true;
                                    }
                                }
                                
                                // `json.JsonValue` and `JsonValue` name the same type: compare
                                // with module qualifiers removed (array<json.JsonValue> too)
                                if (!typesMatch) {
                                    auto unqualified = [](const std::string& type) {
                                        std::string out;
                                        size_t wordStart = 0;
                                        for (char c : type) {
                                            if (c == '.') { out.erase(wordStart); continue; }
                                            out += c;
                                            if (!std::isalnum(static_cast<unsigned char>(c)) && c != '_') wordStart = out.size();
                                        }
                                        return out;
                                    };
                                    typesMatch = unqualified(argType) == unqualified(expectedType);
                                }

                                // Relaxed check for raw Array vs generic Array
                                if (!typesMatch) {
                                    if (argType == "Array" || argType == "array") {
                                        if (expectedType.find("Array<") == 0 || expectedType.find("array<") == 0) {
                                            typesMatch = true;
                                        }
                                    }
                                }

                                if (!typesMatch) {
                                    std::string errorMsg = "Function '" + moduleName + "." + functionName +
                                         "' expects argument " + std::to_string(i + 1) +
                                         " to be of type '" + expectedType + "', found '" + argType + "'";

                                    // Provide helpful hint for unresolved generic types
                                    if (argType == "any" || argType == "T" || argType == "E") {
                                        errorMsg += ".\n       Hint: The generic type could not be inferred. "
                                                    "Try adding a type annotation, e.g.:\n"
                                                    "         val result: " + expectedType + " = expr.unwrap();";
                                    }

                                    error(rightVar->name, errorMsg);
                                }
                            }
                        } else {
                            // No signature available, just validate arguments exist
                            for (const auto& arg : expr.arguments) {
                                arg->accept(*this);
                            }
                        }
                        return;
                    }

                    // Check if this is a user-defined module function
                    // (module was loaded and function was registered in symbol table)
                    bool isLoadedModule = std::find(loadedModules.begin(), loadedModules.end(), moduleName) != loadedModules.end();
                    if (isLoadedModule) {
                        // Look up function in symbol table
                        auto funcSymbol = symbolTable.resolve(functionName);
                        if (funcSymbol && funcSymbol->kind == SymbolKind::FUNCTION) {
                            // Valid user-defined module function call
                            if (auto known = moduleCallShapes.find(moduleName); known != moduleCallShapes.end()) {
                                auto shape = known->second.find(functionName);
                                if (shape != known->second.end()) {
                                    checkCall(rightVar->name, "function", moduleName + "." + functionName, shape->second, expr, piped);
                                }
                            }
                            for (const auto& arg : expr.arguments) {
                                arg->accept(*this);
                            }
                            return;
                        }
                    }

                    // Check if this is a method call on an object (e.g., router.get())
                    // First, check if the left side is a variable (not a module)
                    auto varSymbol = symbolTable.resolve(moduleName);
                    if (varSymbol && varSymbol->kind == SymbolKind::VARIABLE) {
                        std::string objectType = varSymbol->type;

                        // If the type is "module", this is a module function call (e.g., json.stringify)
                        // Handle it like a native function call - allow it if the module is loaded
                        if (objectType == "module") {
                            bool isLoadedMod = std::find(loadedModules.begin(), loadedModules.end(), moduleName) != loadedModules.end();
                            if (isLoadedMod) {
                                // The module has neither a native nor a declaration of that name
                                // (a function, a class to construct, or a value holding a function)
                                if (!incompleteModules.count(moduleName) && !symbolTable.resolve(functionName) &&
                                    !classMembers.count(functionName)) {
                                    error(rightVar->name, "Module '" + moduleName + "' has no function '" + functionName + "'.");
                                }
                                if (auto known = moduleCallShapes.find(moduleName); known != moduleCallShapes.end()) {
                                    auto shape = known->second.find(functionName);
                                    if (shape != known->second.end()) {
                                        checkCall(rightVar->name, "function", moduleName + "." + functionName, shape->second, expr, piped);
                                    }
                                }
                                for (const auto& arg : expr.arguments) {
                                    arg->accept(*this);
                                }
                                return;
                            }
                        }

                        // Strip generics for lookup: "List<T>" -> "List"
                        std::string baseType = objectType;
                        size_t paramStart = baseType.find('<');
                        if (paramStart != std::string::npos) {
                            baseType = baseType.substr(0, paramStart);
                        }

                        // Check if type is "any" or "unknown" - allow any method
                        if (baseType == "any" || baseType == "unknown") {
                            for (const auto& arg : expr.arguments) {
                                arg->accept(*this);
                            }
                            return;
                        }

                        // Check class members for the method
                        if (classMembers.find(baseType) != classMembers.end()) {
                            auto& members = classMembers[baseType];
                            if (members.find(functionName) != members.end()) {
                                if (!isMemberAccessible(baseType, members[functionName])) {
                                    error(rightVar->name, "Member '" + functionName +
                                          "' is private and cannot be accessed from outside class '" + objectType + "'.");
                                }
                                if (isUnimplementedMethod(baseType, functionName)) {
                                    error(rightVar->name, "'" + baseType + "." + functionName +
                                          "' is not implemented: the standard library declares it, but this build of Stratos has no implementation for it.");
                                }
                                if (const CallShape* shape = methodCallShape(baseType, functionName)) {
                                    checkCall(rightVar->name, "method", baseType + "." + functionName, *shape, expr, 0);
                                }
                                // Valid method call - analyze arguments
                                for (const auto& arg : expr.arguments) {
                                    arg->accept(*this);
                                }
                                return;
                            }
                        }

                        // If the type is a known class, allow method calls even if method not found
                        // (might be a native method or defined elsewhere)
                        auto classSymbol = symbolTable.resolve(baseType);
                        if (classSymbol && classSymbol->kind == SymbolKind::CLASS) {
                            // An inherited method
                            if (const CallShape* shape = methodCallShape(baseType, functionName)) {
                                checkCall(rightVar->name, "method", baseType + "." + functionName, *shape, expr, 0);
                            }
                            for (const auto& arg : expr.arguments) {
                                arg->accept(*this);
                            }
                            return;
                        }
                    }
                }
            }
        }
    }

    // Check if this is a prelude function call (auto-imported)
    if (auto* varExpr = dynamic_cast<VariableExpr*>(expr.callee.get())) {
        std::string functionName = varExpr->name.lexeme;
        auto& registry = NativeRegistry::getInstance();

        // Check if this function exists in the prelude module
        if (registry.isNative("prelude", functionName)) {
            // Validate arguments exist
            for (const auto& arg : expr.arguments) {
                arg->accept(*this);
            }
            return;  // Valid prelude function call
        }

        // Check if this is a GC-style class constructor call (e.g., Person("Alice", 30))
        // when GC is disabled, this should produce an error
        if (!memoryConfig.gcEnabled) {
            auto symbol = symbolTable.resolve(functionName);
            if (symbol && symbol->kind == SymbolKind::CLASS) {
                // This is a direct class instantiation without 'new' keyword
                checkGCSyntax(varExpr->name, functionName);
                return; // Don't continue processing - error was emitted
            }

            // Also check if the function name looks like a class (starts with uppercase)
            // and we have class members for it (indicating it's a user-defined class)
            if (!functionName.empty() && std::isupper(functionName[0])) {
                if (classMembers.find(functionName) != classMembers.end()) {
                    checkGCSyntax(varExpr->name, functionName);
                    return;
                }
            }
        }
    }

    // Not a module call or prelude call, process as regular function call
    expr.callee->accept(*this); // Verify function exists (if it's a variable access)

    // A call to one of the program's functions, or the construction of one of its classes:
    // the arguments must fit the parameters (count, names, certain primitive types)
    if (auto* calleeVar = dynamic_cast<VariableExpr*>(expr.callee.get())) {
        const std::string& function = calleeVar->name.lexeme;
        auto symbol = symbolTable.resolve(function);
        // Inside a std module a bare name is the module's own function, also when the
        // program has a function of that name
        const CallShape* ownShape = nullptr;
        if (!loadingModule.empty()) {
            auto own = moduleCallShapes.find(loadingModule);
            if (own != moduleCallShapes.end()) {
                auto found = own->second.find(function);
                if (found != own->second.end()) ownShape = &found->second;
            }
        }
        if (ownShape) {
            checkCall(calleeVar->name, "function", function, *ownShape, expr, piped);
        } else if (symbol && symbol->kind == SymbolKind::FUNCTION && symbol->checkArguments) {
            CallShape shape;
            shape.paramNames = symbol->paramNames;
            shape.paramTypes = symbol->paramTypes;
            shape.requiredParams = symbol->requiredParams;
            shape.isVariadic = symbol->isVariadic;
            checkCall(calleeVar->name, "function", function, shape, expr, piped);
        } else if (symbol && symbol->kind == SymbolKind::CLASS) {
            if (const CallShape* constructor = methodCallShape(function, "constructor")) {
                checkCall(calleeVar->name, "the constructor of", function, *constructor, expr, piped);
            }
        }
    }

    // The callee must be callable. A plain variable of a primitive type (or a literal) never
    // is; functions, classes, lambdas held in variables and dynamically typed values pass.
    if (auto* calleeVar = dynamic_cast<VariableExpr*>(expr.callee.get())) {
        std::string calleeType = certainType(calleeVar);
        if (!calleeType.empty()) {
            error(calleeVar->name, "'" + calleeVar->name.lexeme + "' is not callable: it is a variable of type '" + calleeType + "'.");
        }
    } else if (dynamic_cast<LiteralExpr*>(expr.callee.get())) {
        error(expr.paren, "A literal value is not callable.");
    }

    for (const auto& arg : expr.arguments) {
        arg->accept(*this);
    }
}

void SemanticAnalyzer::visit(IndexExpr& expr) {
    // Validate object and index expressions
    expr.object->accept(*this);
    expr.index->accept(*this);
}

void SemanticAnalyzer::visit(GroupingExpr& expr) {
    expr.expression->accept(*this);
}

void SemanticAnalyzer::visit(CastExpr& expr) {
    expr.expression->accept(*this);
    // Future: Verify if cast is valid (e.g. primitive to primitive)
}

void SemanticAnalyzer::visit(AwaitExpr& expr) {
    if (!currentFunctionIsAsync) {
        error(expr.keyword, "Can only use 'await' inside an async function.");
    }

    expr.expression->accept(*this);
    std::string type = inferType(expr.expression.get());

    // Check if type is awaitable (Promise<T> or Future<T>)
    if (type.find("Promise<") == 0 || type.find("Future<") == 0) {
        // Valid
    } else if (type != "any" && type != "unknown") {
        // Warning or error? For now allow any for dynamic behavior, but warn/error on known non-awaitables
        // error(expr.keyword, "Expression of type '" + type + "' is not awaitable.");
    }

    lastExprType = "any"; // Ideally T from Promise<T>
    if (type.find("<") != std::string::npos && type.back() == '>') {
        size_t start = type.find("<") + 1;
        lastExprType = type.substr(start, type.length() - start - 1);
    }
}

void SemanticAnalyzer::visit(MapLiteralExpr& expr) {
    for (const auto& pair : expr.entries) {
        pair.second->accept(*this);
    }
}

void SemanticAnalyzer::visit(ArrayLiteralExpr& expr) {
    for (const auto& element : expr.elements) {
        element->accept(*this);
    }
}

void SemanticAnalyzer::visit(LambdaExpr& expr) {
    bool previousAsync = currentFunctionIsAsync;
    currentFunctionIsAsync = expr.isAsync;
    std::string previousReturnType = currentFunctionReturnType;
    currentFunctionReturnType.clear(); // lambda return types are not declared in the AST

    symbolTable.enterScope();
    for (const auto& param : expr.params) {
        symbolTable.define(Symbol::Variable(param.lexeme, "any", false, false, param.line, param.column, param.file));
    }
    if (expr.body) {
        // If body is a BlockStmt, visit its statements directly to avoid
        // double scope nesting (BlockStmt::visit also calls enterScope/exitScope)
        if (auto* block = dynamic_cast<BlockStmt*>(expr.body.get())) {
            for (size_t i = 0; i < block->statements.size(); ++i) {
                if (block->statements[i]) {
                    block->statements[i]->accept(*this);
                }
            }
        } else {
            expr.body->accept(*this);
        }
    }
    symbolTable.exitScope();

    currentFunctionIsAsync = previousAsync;
    currentFunctionReturnType = previousReturnType;
}

// If `cond` is a destructuring pattern, analyzes its non-binding parts, appends the names
// it binds, and returns true. A bare unknown identifier counts as a pattern (it names the
// subject) only when the case has a guard.
bool SemanticAnalyzer::collectPatternBindings(Expr* cond, bool hasGuard, std::vector<Token>& bindings) {
    if (auto* name = dynamic_cast<VariableExpr*>(cond)) {
        if (hasGuard && (name->name.lexeme == "_" || !symbolTable.resolve(name->name.lexeme))) {
            if (name->name.lexeme != "_") bindings.push_back(name->name);
            return true;
        }
        return false;
    }
    auto* call = dynamic_cast<CallExpr*>(cond);
    if (!call) return false;

    bool isConstructor = false;
    if (auto* callee = dynamic_cast<VariableExpr*>(call->callee.get())) {
        const std::string& n = callee->name.lexeme;
        isConstructor = n == "Some" || n == "Ok" || n == "Err";
    } else if (auto* dot = dynamic_cast<BinaryExpr*>(call->callee.get())) {
        // Enum.Variant(...): the left side must be a known name (the enum)
        auto* owner = dynamic_cast<VariableExpr*>(dot->left.get());
        auto* variant = dynamic_cast<VariableExpr*>(dot->right.get());
        isConstructor = dot->op.type == TokenType::DOT && owner && variant &&
                        symbolTable.resolve(owner->name.lexeme + "." + variant->name.lexeme);
    }
    if (!isConstructor) return false;

    for (const auto& arg : call->arguments) {
        if (auto* name = dynamic_cast<VariableExpr*>(arg.get())) {
            if (name->name.lexeme != "_") bindings.push_back(name->name);
        } else if (!collectPatternBindings(arg.get(), false, bindings)) {
            arg->accept(*this); // a literal or expression the payload must equal
        }
    }
    return true;
}

void SemanticAnalyzer::visit(WhenExpr& expr) {
    bool usedAsValue = !whenIsStatement;
    whenIsStatement = false; // Does not hold for what is nested in this `when`
    if (expr.condition) {
        expr.condition->accept(*this);
    }
    if (usedAsValue && expr.condition) checkWhenCoverage(expr);
    
    // Analyze cases
    for (const auto& c : expr.cases) {
        std::vector<Token> bindings;
        std::vector<std::string> firstAlternative;
        for (const auto& cond : c.conditions) {
            // `in low..high` and `is Type` conditions are unary nodes with a word operator
            if (auto* unary = dynamic_cast<UnaryExpr*>(cond.get())) {
                if (unary->op.type == TokenType::IDENTIFIER && unary->op.lexeme == "is") {
                    if (!expr.condition) {
                        error(unary->op, "'is' requires a subject: write 'when value { is Type -> ... }'.");
                    }
                    continue; // The operand is a type name, not a variable
                }
                if (unary->op.type == TokenType::IDENTIFIER && unary->op.lexeme == "in") {
                    if (!expr.condition) {
                        error(unary->op, "'in' requires a subject: write 'when value { in a..b -> ... }'.");
                    }
                    unary->right->accept(*this);
                    continue;
                }
            }
            // Destructuring pattern (Some(v), Ok(v), Err(e), Enum.Variant(a, b)) or, in a
            // guarded case, a new name for the subject (`n if n > 3 ->`): the names it
            // introduces are declared in the case's scope below, not looked up here.
            size_t boundBefore = bindings.size();
            bool isPattern = expr.condition && collectPatternBindings(cond.get(), c.guard != nullptr, bindings);
            if (c.conditions.size() > 1) {
                // `A(x), B(x) ->`: whichever alternative matches, the body sees the same names
                std::vector<std::string> names;
                for (size_t i = boundBefore; i < bindings.size(); ++i) names.push_back(bindings[i].lexeme);
                std::sort(names.begin(), names.end());
                if (&cond == &c.conditions.front()) {
                    firstAlternative = names;
                } else if (names != firstAlternative) {
                    std::string message = "The alternatives of one 'when' case must bind the same names: the case "
                                          "body runs for any of them.";
                    if (!bindings.empty()) error(bindings.back(), message);
                    else error(message);
                }
            }
            if (isPattern) {
                continue;
            }
            cond->accept(*this);

            // A value condition is compared with the subject, so their types must agree.
            // Checked only when both are known for certain; int/double/float mix freely.
            if (expr.condition) {
                std::string subjectType = certainType(expr.condition.get());
                std::string conditionType = certainType(cond.get());
                auto isNumeric = [](const std::string& t) { return t == "int" || t == "double" || t == "float"; };
                if (!subjectType.empty() && !conditionType.empty() && subjectType != conditionType &&
                    !(isNumeric(subjectType) && isNumeric(conditionType))) {
                    std::string message = "'when' branch value of type '" + conditionType +
                        "' can never match the subject of type '" + subjectType + "'.";
                    if (auto* condVar = dynamic_cast<VariableExpr*>(cond.get())) {
                        error(condVar->name, message);
                    } else {
                        error(message); // literals carry no source position
                    }
                }
            }
        }
        
        symbolTable.enterScope();
        for (const auto& name : bindings) {
            if (!symbolTable.isDefinedInCurrentScope(name.lexeme)) {
                symbolTable.define(Symbol::Variable(name.lexeme, "any", false, true));
            }
        }
        if (c.guard) c.guard->accept(*this);
        if (c.body) c.body->accept(*this);
        symbolTable.exitScope();
    }
    
    // Set type of the whole expression based on the first case's body (implied)
    // or just "any" / "unknown" for now since bodies are Stmts (BlockStmt usually)
    // If we want `val x = when...`, the body must yield a value.
    // Since Stratos is statement-oriented, `when` returning a value might need logic similar to Rust's block expressions.
    // For now, we assume implicit return or "any".
}

void SemanticAnalyzer::visit(ExpectExpr& expr) {
    if (expr.expression) expr.expression->accept(*this);
    if (expr.elseBlock) {
        symbolTable.enterScope();
        if (!expr.errorName.lexeme.empty()) {
            symbolTable.define(Symbol::Variable(expr.errorName.lexeme, "any", false, false, expr.errorName.line,
                                                expr.errorName.column, expr.errorName.file));
        }
        expr.elseBlock->accept(*this);
        symbolTable.exitScope();
        // The value of the expression is used only when the operand succeeded, so the
        // block has to leave: return, break, continue, throw or exit
        if (!definitelyLeaves(expr.elseBlock.get())) {
            error(expr.keyword, "The 'else' block of 'expect' must leave with return, break, continue or throw: "
                                "when it runs there is no value to go on with.");
        }
    }
    lastExprType = "any";
}

void SemanticAnalyzer::visit(IfExpr& expr) {
    expr.condition->accept(*this);
    std::vector<std::string> presentIfTrue, presentIfFalse;
    collectPresence(expr.condition.get(), true, presentIfTrue);
    collectPresence(expr.condition.get(), false, presentIfFalse);
    visitNarrowed(presentIfTrue, [&] { expr.thenBranch->accept(*this); });
    visitNarrowed(presentIfFalse, [&] { expr.elseBranch->accept(*this); });
    lastExprType = "any";
}

void SemanticAnalyzer::visit(ThrowExpr& expr) {
    expr.value->accept(*this);
    lastExprType = "any";
}

void SemanticAnalyzer::visit(ElvisExpr& expr) {
    expr.left->accept(*this);
    expr.right->accept(*this);
    lastExprType = "any";
}

void SemanticAnalyzer::visit(SafeNavExpr& expr) {
    expr.subject->accept(*this);
    std::string subjectType = inferType(expr.subject.get());
    if (isNonOptionalType(subjectType)) {
        warning(expr.op, "'?.' is not needed here: the value is of type '" + subjectType +
                         "', which is never None. Use '.'.");
    }
    expr.access->accept(*this);
    lastExprType = "any";
}

void SemanticAnalyzer::visit(SteppedRangeExpr& expr) {
    expr.from->accept(*this);
    expr.to->accept(*this);
    expr.step->accept(*this);
    lastExprType = "any";
}

void SemanticAnalyzer::visit(GoStmt& stmt) {
    stmt.target->accept(*this);
}

void SemanticAnalyzer::visit(TryStmt& stmt) {
    if (stmt.tryBlock) stmt.tryBlock->accept(*this);
    for (auto& clause : stmt.catches) {
        symbolTable.enterScope();
        if (!clause.variable.lexeme.empty()) {
            // Runtime errors are surfaced as Error objects; thrown values keep their own type,
            // so only trust the annotation when it names Error.
            std::string type = (clause.type == "Error" || clause.type == "io.Error") ? "Error" : "any";
            symbolTable.define(Symbol::Variable(clause.variable.lexeme, type, false, false,
                                                clause.variable.line, clause.variable.column, clause.variable.file));
        }
        // Visit the statements directly: BlockStmt::visit would open a second scope
        if (auto* block = dynamic_cast<BlockStmt*>(clause.block.get())) {
            for (const auto& s : block->statements) {
                if (s) s->accept(*this);
            }
        } else if (clause.block) {
            clause.block->accept(*this);
        }
        symbolTable.exitScope();
    }
    if (stmt.finallyBlock) stmt.finallyBlock->accept(*this);
}

void SemanticAnalyzer::visit(InterpolatedStringExpr& expr) {
    // Analyze each interpolated expression part
    for (auto& part : expr.parts) {
        if (part.isExpression && part.expression) {
            part.expression->accept(*this);
        }
    }
    // Result type is always string
}

// --- Statements ---

// An array or map literal given to a variable declared Array<T> or Map<K, V>: every
// element (every value) whose type is certain must be a T (a V). int, double and float
// convert into each other.
void SemanticAnalyzer::checkLiteralElements(const Token& name, const std::string& declared, Expr* literal,
                                            const std::string& whole) {
    std::string type;
    for (char c : declared) {
        if (c != ' ') type += c;
    }
    std::string lower = type;
    for (char& c : lower) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    if (type.empty() || type.back() != '>') return;
    auto isNumeric = [](const std::string& t) { return t == "int" || t == "double" || t == "float"; };
    auto checkOne = [&](Expr* element, const std::string& wanted, const std::string& what) {
        if (!element) return;
        if (wanted.find('<') != std::string::npos) {
            checkLiteralElements(name, wanted, element, whole);
            return;
        }
        if (wanted != "string" && wanted != "bool" && !isNumeric(wanted)) return;
        std::string actual = certainType(element);
        if (actual.empty() || actual == wanted || (isNumeric(wanted) && isNumeric(actual))) return;
        error(name, "Type mismatch: " + what + " of '" + name.lexeme + "' is of type '" + actual +
              "', but '" + name.lexeme + "' is declared as '" + whole + "'.");
    };
    if (lower.rfind("array<", 0) == 0) {
        auto* array = dynamic_cast<ArrayLiteralExpr*>(literal);
        if (!array) return;
        std::string element = type.substr(6, type.size() - 7);
        for (size_t i = 0; i < array->elements.size(); ++i) {
            checkOne(array->elements[i].get(), element, "element " + std::to_string(i + 1));
        }
    } else if (lower.rfind("map<", 0) == 0) {
        auto* map = dynamic_cast<MapLiteralExpr*>(literal);
        if (!map) return;
        // The value type follows the first comma that is not inside <...>
        std::string inner = type.substr(4, type.size() - 5);
        int depth = 0;
        size_t comma = std::string::npos;
        for (size_t i = 0; i < inner.size() && comma == std::string::npos; ++i) {
            if (inner[i] == '<') depth++;
            else if (inner[i] == '>') depth--;
            else if (inner[i] == ',' && depth == 0) comma = i;
        }
        if (comma == std::string::npos) return;
        std::string value = inner.substr(comma + 1);
        for (const auto& entry : map->entries) {
            checkOne(entry.second.get(), value, "the value for \"" + entry.first + "\"");
        }
    }
}

void SemanticAnalyzer::visit(VarDecl& stmt) {
    // 1. Analyze initializer first (so it can't refer to the variable being declared)
    if (stmt.initializer) {
        stmt.initializer->accept(*this);
    }

    // 2. Define variable in current scope
    std::string type = stmt.typeName;
    if (type.empty()) {
        if (stmt.initializer) {
            type = inferType(stmt.initializer.get());
        } else {
            type = "any";
        }
    }
    if (!stmt.typeName.empty()) {
        checkTypeName(stmt.name, stmt.typeName);

        // A literal (or a variable of known primitive type) of the wrong primitive type.
        // int, double and float convert into each other.
        auto isNumeric = [](const std::string& t) { return t == "int" || t == "double" || t == "float"; };
        const std::string& declared = stmt.typeName;
        std::string actual = stmt.initializer ? certainType(stmt.initializer.get()) : "";
        if (!actual.empty() && (declared == "string" || declared == "bool" || isNumeric(declared)) &&
            declared != actual && !(isNumeric(declared) && isNumeric(actual))) {
            error(stmt.name, "Type mismatch: '" + stmt.name.lexeme + "' is declared as '" + declared +
                  "' but its initialiser is of type '" + actual + "'.");
        }
        if (stmt.initializer) checkLiteralElements(stmt.name, declared, stmt.initializer.get(), declared);
        if (stmt.initializer) {
            checkWrappedValue(stmt.name, declared, stmt.initializer.get(), "'" + stmt.name.lexeme + "' is declared as");
        }
        auto* none = dynamic_cast<LiteralExpr*>(stmt.initializer.get());
        if (none && none->type == TokenType::NONE && isNonOptionalType(declared)) {
            error(stmt.name, "None cannot be assigned to '" + stmt.name.lexeme + "': its type is '" + declared +
                  "'. Declare it as '" + declared + "?' to allow None.");
        }
    }
    forgetPresence(stmt.name.lexeme); // A new variable of this name: nothing is known about it
    if (!assignedPaths.empty()) assignedPaths.pop_back();

    Symbol symbol = Symbol::Variable(stmt.name.lexeme, type, stmt.isMutable, stmt.isPublic, stmt.name.line, stmt.name.column, stmt.name.file);
    // Fields are assigned through `this` in constructors; only variables are tracked
    symbol.isVal = !stmt.isMutable && (currentClassName.empty() || !currentFunctionName.empty());

    if (!symbolTable.define(symbol)) {
        error(stmt.name, "Variable '" + stmt.name.lexeme + "' is already defined in this scope.");
    }
}

void SemanticAnalyzer::visit(FunctionDecl& stmt) {
    // Try to define function name in current scope (may already be defined from first pass for top-level functions)
    std::vector<std::string> paramTypes;
    for (const auto& param : stmt.parameters) {
        paramTypes.push_back(param.type);
    }
    
    Symbol funcSymbol = Symbol::Function(stmt.name.lexeme, paramTypes, stmt.returnType, stmt.isPublic, stmt.isAsync);
    if (!symbolTable.define(funcSymbol)) {
        // Only error if we're in a class (class methods should be defined fresh)
        // Top-level functions are expected to fail here due to first pass registration
        if (!currentClassName.empty()) {
            error(stmt.name, "Function '" + stmt.name.lexeme + "' is already defined.");
        }
    }

    for (const auto& param : stmt.parameters) {
        checkTypeName(param.name, param.type);
    }
    checkTypeName(stmt.name, stmt.returnType);

    // Only analyze body if it exists (skip function declarations without bodies)
    if (!stmt.body) {
        return;
    }

    // A function that promises a primitive value must return on every path
    if (stmt.returnType == "int" || stmt.returnType == "double" || stmt.returnType == "float" ||
        stmt.returnType == "string" || stmt.returnType == "bool") {
        bool returns = false;
        for (const auto& s : *stmt.body) {
            if (definitelyReturns(s.get())) { returns = true; break; }
        }
        if (!returns) {
            error(stmt.name, "Missing return: '" + stmt.name.lexeme + "' is declared to return '" + stmt.returnType +
                  "' but can reach the end of its body without returning a value.");
        }
    }

    // Enter new scope for function body
    // Debug statements removed Visiting FunctionDecl '" << stmt.name.lexeme << "', currentClassName='" << currentClassName << "'" << std::endl;
    symbolTable.enterScope();

    // If we're in a class, define 'this' in the method scope
    if (!currentClassName.empty()) {
        // Debug statements removed Defining 'this' in FunctionDecl scope with type '" << currentClassName << "'" << std::endl;
        symbolTable.define(Symbol::Variable("this", currentClassName, false));
    }

    // Define parameters as variables
    for (const auto& param : stmt.parameters) {
        Symbol paramSym = Symbol::Variable(param.name.lexeme, param.type, false, false, param.name.line, param.name.column, param.name.file);
        symbolTable.define(paramSym);

        // Analyze default value if present
        if (param.defaultValue) {
            param.defaultValue->accept(*this);
        }
    }

    // Analyze body
    bool previousAsync = currentFunctionIsAsync;
    currentFunctionIsAsync = stmt.isAsync;
    std::string previousReturnType = currentFunctionReturnType;
    currentFunctionReturnType = stmt.returnType;
    auto outerPresent = std::move(presentOptionals);
    presentOptionals.clear();
    std::string previousFunctionName = currentFunctionName;
    currentFunctionName = stmt.name.lexeme;

    for (const auto& s : *stmt.body) {
        if (s) s->accept(*this);
    }

    currentFunctionIsAsync = previousAsync;
    presentOptionals = std::move(outerPresent);
    currentFunctionReturnType = previousReturnType;
    currentFunctionName = previousFunctionName;

    // Exit scope
    symbolTable.exitScope();
}

void SemanticAnalyzer::visit(ClassDecl& stmt) {
    // Try to define class (may already be defined from first pass)
    symbolTable.define(Symbol{stmt.name.lexeme, SymbolKind::CLASS, stmt.name.lexeme, false});

    // A class must implement every method of the interface it names
    auto own = classShapes.find(stmt.name.lexeme);
    if (!stmt.isInterface && stmt.superclass && own != classShapes.end() && !own->second.ambiguous) {
        // Methods the class has (its own, inherited, or given a body by an interface) and
        // the ones its interfaces require
        std::unordered_set<std::string> implemented;
        std::vector<std::pair<std::string, std::string>> required; // method, interface
        std::vector<std::string> pending{stmt.name.lexeme};
        std::vector<std::string> superclasses;
        bool certain = true;
        for (size_t i = 0; i < pending.size() && i < 64; ++i) {
            auto shape = classShapes.find(pending[i]);
            if (shape == classShapes.end() || shape->second.ambiguous) { certain = false; break; }
            implemented.insert(shape->second.implemented.begin(), shape->second.implemented.end());
            if (shape->second.isInterface) {
                for (const auto& method : shape->second.required) required.emplace_back(method, pending[i]);
            }
            if (i == 0) {
                for (const auto& parent : shape->second.parents) {
                    auto parentShape = classShapes.find(parent);
                    if (parentShape != classShapes.end() && !parentShape->second.isInterface) superclasses.push_back(parent);
                }
            }
            pending.insert(pending.end(), shape->second.parents.begin(), shape->second.parents.end());
        }
        if (superclasses.size() > 1) {
            error(stmt.name, "Class '" + stmt.name.lexeme + "' names more than one superclass ('" + superclasses[0] +
                  "' and '" + superclasses[1] + "'): a class extends at most one class; the rest must be interfaces.");
        }
        if (certain) {
            for (const auto& [method, interfaceName] : required) {
                if (!implemented.count(method)) {
                    error(stmt.name, "Class '" + stmt.name.lexeme + "' does not implement method '" + method +
                          "' of interface '" + interfaceName + "'.");
                    continue;
                }
                // The class's own version must take and return what the interface says
                auto declared = classShapes[interfaceName].signatures.find(method);
                auto given = own->second.signatures.find(method);
                if (declared != classShapes[interfaceName].signatures.end() && given != own->second.signatures.end() &&
                    declared->second.first != given->second.first &&
                    declared->second.first.find("any") == std::string::npos &&
                    given->second.first.find("any") == std::string::npos) {
                    error(stmt.name, "Method '" + method + "' of class '" + stmt.name.lexeme + "' does not match interface '" +
                          interfaceName + "': it is declared as " + declared->second.second + ", but the class has " +
                          given->second.second + ".");
                }
            }
        }
    }

    // `override fn m()`: some parent class or interface must have a method m
    for (const auto& memberStmt : stmt.methods) {
        auto* method = dynamic_cast<FunctionDecl*>(memberStmt.get());
        if (!method || !method->isOverride) continue;
        bool found = false, certain = own != classShapes.end() && !own->second.ambiguous;
        std::vector<std::string> pending;
        if (certain) pending = own->second.parents;
        for (size_t i = 0; i < pending.size() && i < 64 && !found; ++i) {
            auto shape = classShapes.find(pending[i]);
            if (shape == classShapes.end() || shape->second.ambiguous) { certain = false; break; }
            const auto& has = shape->second;
            found = std::find(has.implemented.begin(), has.implemented.end(), method->name.lexeme) != has.implemented.end() ||
                    std::find(has.required.begin(), has.required.end(), method->name.lexeme) != has.required.end();
            pending.insert(pending.end(), has.parents.begin(), has.parents.end());
        }
        if (certain && !found) {
            error(method->name, "'" + method->name.lexeme + "' is marked 'override', but no parent class or interface of '" +
                  stmt.name.lexeme + "' has a method with that name.");
        }
    }

    // Set current class context
    std::string previousClassName = currentClassName;
    currentClassName = stmt.name.lexeme;
    // Debug statements removed Visiting ClassDecl for '" << stmt.name.lexeme << "', setting currentClassName" << std::endl;

    symbolTable.enterScope();
    // Define 'this'
    // Debug statements removed Defining 'this' in ClassDecl scope for '" << stmt.name.lexeme << "'" << std::endl;
    symbolTable.define(Symbol::Variable("this", stmt.name.lexeme, false, false, stmt.name.line, stmt.name.column, stmt.name.file));

    for (const auto& member : stmt.methods) {
        if (member) {
            member->accept(*this);
        }
    }

    symbolTable.exitScope();

    // Restore previous class context
    currentClassName = previousClassName;
}

void SemanticAnalyzer::visit(EnumDecl& stmt) {
    noteEnum(stmt);
    // Register the enum type itself (may already be defined from first pass)
    symbolTable.define(Symbol{stmt.name.lexeme, SymbolKind::CLASS, stmt.name.lexeme, false});

    // Register each enum value as a constant (may already be defined from first pass)
    // Enum values are accessed as EnumName.VALUE, so we store them with dotted names
    for (const auto& value : stmt.values) {
        std::string fullName = stmt.name.lexeme + "." + value.lexeme;
        // Register as a variable (constant) of the enum type
        symbolTable.define(Symbol::Variable(fullName, stmt.name.lexeme, false));
    }
}

void SemanticAnalyzer::visit(TypeAliasDecl& stmt) {
    // Register the type alias as a class/type so it can be used in type annotations
    // The aliased type is stored in the symbol's type field
    symbolTable.define(Symbol::Class(stmt.name.lexeme, stmt.aliasedType, false,
                                      stmt.name.line, stmt.name.column, stmt.name.file));
}

void SemanticAnalyzer::visit(PackageDecl& stmt) {
    // Debug statements removed Visiting PackageDecl '" << stmt.name.lexeme << "' with " << stmt.declarations.size() << " declarations" << std::endl;
    // Package declaration (like "package main;") just declares what package
    // this file belongs to - it doesn't create a symbol in the namespace.
    // Don't define the package name as a symbol to avoid conflicts.
    // NOTE: Package imports (via 'use' keyword) would be different.

    // Register the package name as a module so self-references work
    // (e.g., regex.matches() inside the regex package)
    symbolTable.define(Symbol::Variable(stmt.name.lexeme, "module", false));
    if (std::find(loadedModules.begin(), loadedModules.end(), stmt.name.lexeme) == loadedModules.end()) {
        loadedModules.push_back(stmt.name.lexeme);
    }

    // Inside a package other than main its own names come first, and it may call its
    // private functions
    std::string outerModule = loadingModule;
    if (stmt.name.lexeme != "main" && loadingModule.empty()) loadingModule = stmt.name.lexeme;
    struct Restore {
        std::string& target; std::string value;
        ~Restore() { target = value; }
    } restore{loadingModule, outerModule};

    // Process declarations within the package without creating a new scope
    for (size_t i = 0; i < stmt.declarations.size(); ++i) {
        if (stmt.declarations[i]) {
            if (auto* classDecl = dynamic_cast<ClassDecl*>(stmt.declarations[i].get())) {
                // Debug statements removed   - Declaration " << i << ": ClassDecl '" << classDecl->name.lexeme << "'" << std::endl;
            } else if (auto* funcDecl = dynamic_cast<FunctionDecl*>(stmt.declarations[i].get())) {
                // Debug statements removed   - Declaration " << i << ": FunctionDecl '" << funcDecl->name.lexeme << "'" << std::endl;
            }
            stmt.declarations[i]->accept(*this);
        }
    }
}

void SemanticAnalyzer::visit(UseStmt& stmt) {
    // Load the module if not already loaded
    std::string moduleName = stmt.moduleName.lexeme;

    // Handle "std/xxx" module names: use short name for registration
    std::string registerName = moduleName;
    if (moduleName.starts_with("std/")) {
        registerName = moduleName.substr(4);
    }
    // Nested paths ("std/encoding/json", `use net.http;`) are bound under their last segment
    size_t lastSlash = registerName.rfind('/');
    if (lastSlash != std::string::npos) {
        registerName = registerName.substr(lastSlash + 1);
    }

    // Check if already loaded
    bool alreadyLoaded = std::find(loadedModules.begin(), loadedModules.end(), moduleName) != loadedModules.end()
                      || std::find(loadedModules.begin(), loadedModules.end(), registerName) != loadedModules.end();

    if (!alreadyLoaded) {
        // Check if this is a native module (implemented in C++ via NativeRegistry)
        auto& registry = NativeRegistry::getInstance();
        bool isNativeModule = registry.hasModule(registerName);

        // Try to load as a source file module (even for native modules - they can have .st implementations)
        loadModule(moduleName);

        // Register as loaded (loadModule already adds to loadedModules)
        if (std::find(loadedModules.begin(), loadedModules.end(), moduleName) == loadedModules.end()) {
            loadedModules.push_back(moduleName);
        }
        if (registerName != moduleName && std::find(loadedModules.begin(), loadedModules.end(), registerName) == loadedModules.end()) {
            loadedModules.push_back(registerName);
        }
    }

    // `use strings.{toUpper, noSuchName};`: every listed name must be something the module has
    if (!incompleteModules.count(registerName)) {
        for (const auto& symbol : stmt.symbols) {
            if (!symbolTable.resolve(symbol.lexeme)) {
                error(symbol, "Module '" + registerName + "' has no '" + symbol.lexeme + "' to import.");
            }
        }
    }

    // ALWAYS define the module name as a variable in the current scope
    // Use the short name (e.g., "gui" not "std/gui") so gui.Text() works
    symbolTable.define(Symbol::Variable(registerName, "module", false, false, stmt.moduleName.line, stmt.moduleName.column, stmt.moduleName.file));
}

void SemanticAnalyzer::visit(BlockStmt& stmt) {
    symbolTable.enterScope();
    for (size_t i = 0; i < stmt.statements.size(); ++i) {
        if (stmt.statements[i]) {
            stmt.statements[i]->accept(*this);
        }
    }
    symbolTable.exitScope();
}

void SemanticAnalyzer::visit(ExpressionStmt& stmt) {
    // A `when` whose value is not used does not have to cover every case
    bool previous = whenIsStatement;
    whenIsStatement = dynamic_cast<WhenExpr*>(stmt.expression.get()) != nullptr;
    stmt.expression->accept(*this);
    whenIsStatement = previous;
}

void SemanticAnalyzer::visit(PrintStmt& stmt) {
    stmt.expression->accept(*this);
}

void SemanticAnalyzer::visit(IfStmt& stmt) {
    stmt.condition->accept(*this);
    std::vector<std::string> presentIfTrue, presentIfFalse;
    collectPresence(stmt.condition.get(), true, presentIfTrue);
    collectPresence(stmt.condition.get(), false, presentIfFalse);
    visitNarrowed(presentIfTrue, [&] { stmt.thenBranch->accept(*this); });
    if (stmt.elseBranch) visitNarrowed(presentIfFalse, [&] { stmt.elseBranch->accept(*this); });
    // `if u == None { return; }`: what follows runs only when the condition was false
    if (definitelyLeaves(stmt.thenBranch.get())) {
        presentOptionals.insert(presentIfFalse.begin(), presentIfFalse.end());
    }
    if (stmt.elseBranch && definitelyLeaves(stmt.elseBranch.get())) {
        presentOptionals.insert(presentIfTrue.begin(), presentIfTrue.end());
    }
}

void SemanticAnalyzer::visit(WhileStmt& stmt) {
    loopDepth++;
    visitLoop([&] {
        stmt.condition->accept(*this);
        std::vector<std::string> present;
        collectPresence(stmt.condition.get(), true, present);
        visitNarrowed(present, [&] { stmt.body->accept(*this); });
    });
    loopDepth--;
}

void SemanticAnalyzer::visit(ForStmt& stmt) {
    // Analyze the iterable expression first (in outer scope)
    stmt.iterable->accept(*this);

    loopDepth++;

    // Enter new scope for loop variable and body
    symbolTable.enterScope();

    // Define the loop variable in this scope
    // For now, use the provided type or infer from iterable if possible
    std::string loopVarType = stmt.varType;
    if (loopVarType.empty()) {
        std::string iterableType = inferType(stmt.iterable.get());
        if (iterableType.find("Array<") == 0 && iterableType.back() == '>') {
             loopVarType = iterableType.substr(6, iterableType.length() - 7);
        } else if (iterableType == "string") {
             loopVarType = "char";
        } else {
             loopVarType = "any";
        }
    }
    
    Symbol loopVar = Symbol::Variable(stmt.variable.lexeme, loopVarType, stmt.isMutable);
    if (!symbolTable.define(loopVar)) {
        error(stmt.variable, "Loop variable '" + stmt.variable.lexeme + "' is already defined in this scope.");
    }

    // Analyze loop body
    visitLoop([&] { stmt.body->accept(*this); });

    // Exit loop scope
    symbolTable.exitScope();

    loopDepth--;
}

void SemanticAnalyzer::visit(ReturnStmt& stmt) {
    if (stmt.value) {
        stmt.value->accept(*this);
    }
    if (auto* none = dynamic_cast<LiteralExpr*>(stmt.value.get());
        none && none->type == TokenType::NONE && isNonOptionalType(currentFunctionReturnType)) {
        error(stmt.keyword, "None cannot be returned: the function is declared to return '" + currentFunctionReturnType +
              "'. Declare it as '" + currentFunctionReturnType + "?' to allow None.");
    }

    // Check the returned value against the declared return type. Only primitive return
    // types and values whose type is known for certain are compared; int/double/float are
    // interchangeable (the runtime converts between them).
    const std::string& declared = currentFunctionReturnType;
    auto isNumeric = [](const std::string& t) { return t == "int" || t == "double" || t == "float"; };
    if (stmt.value) {
        checkWrappedValue(stmt.keyword, declared, stmt.value.get(), "the function is declared to return");
        std::string actual = certainType(stmt.value.get());
        if (!actual.empty()) {
            if (declared == "void") {
                error(stmt.keyword, "Function is declared 'void' but returns a value of type '" + actual + "'.");
            } else if ((declared == "string" || declared == "bool" || isNumeric(declared)) && declared != actual &&
                       !(isNumeric(declared) && isNumeric(actual))) {
                error(stmt.keyword, "Return type mismatch: function is declared to return '" + declared +
                      "' but returns '" + actual + "'.");
            }
        }
    } else if (declared == "string" || declared == "bool" || isNumeric(declared)) {
        error(stmt.keyword, "Function is declared to return '" + declared + "' but this 'return' has no value.");
    }
}

void SemanticAnalyzer::visit(BreakStmt& stmt) {
    if (loopDepth == 0) {
        error(stmt.keyword, "'break' cannot be used outside of a loop.");
    }
}

void SemanticAnalyzer::visit(ContinueStmt& stmt) {
    if (loopDepth == 0) {
        error(stmt.keyword, "'continue' cannot be used outside of a loop.");
    }
}

void SemanticAnalyzer::visit(DeferStmt& stmt) {
    // Analyze the deferred statement
    if (stmt.statement) {
        stmt.statement->accept(*this);
    }
}

void SemanticAnalyzer::visit(DestructuringDecl& stmt) {
    // Analyze the initializer expression
    if (stmt.initializer) {
        stmt.initializer->accept(*this);
    }
    // Define each variable in the destructuring pattern
    for (const auto& name : stmt.names) {
        symbolTable.define(Symbol{name.lexeme, SymbolKind::VARIABLE, "any", stmt.isMutable, false, false});
    }
}

void SemanticAnalyzer::visit(SelectStmt& stmt) {
    for (auto& selectCase : stmt.cases) {
        if (selectCase.channel) selectCase.channel->accept(*this);
        if (selectCase.sendValue) selectCase.sendValue->accept(*this);
        // Define the receive variable if present
        if (!selectCase.variable.lexeme.empty() && selectCase.kind == SelectCase::Kind::RECEIVE) {
            symbolTable.define(Symbol{selectCase.variable.lexeme, SymbolKind::VARIABLE, "any", false, false, false});
        }
        if (selectCase.body) selectCase.body->accept(*this);
    }
}

void SemanticAnalyzer::loadModule(const std::string& moduleName) {
    namespace fs = std::filesystem;

    // Handle "std/xxx" module names: strip "std/" prefix to avoid double "std/std/xxx"
    std::string searchName = moduleName;
    if (moduleName.starts_with("std/")) {
        searchName = moduleName.substr(4);
    }

    // Get executable directory for binary-relative std lookup
    std::vector<std::string> exeStdDirs;
#ifdef __linux__
    {
        char exeBuf[4096];
        ssize_t len = readlink("/proc/self/exe", exeBuf, sizeof(exeBuf) - 1);
        if (len != -1) {
            exeBuf[len] = '\0';
            // <repo>/src/build/stratos beside <repo>/std, or an installed binary:
            // <prefix>/bin/stratos with <prefix>/lib/stratos/std or <prefix>/share/stratos/std
            fs::path binDir = fs::path(exeBuf).parent_path();
            exeStdDirs.push_back((binDir.parent_path().parent_path() / "std").string());
            exeStdDirs.push_back((binDir.parent_path() / "lib" / "stratos" / "std").string());
            exeStdDirs.push_back((binDir.parent_path() / "share" / "stratos" / "std").string());
        }
    }
#endif

    // Possible module file locations
    std::vector<std::string> searchPaths = {
        // Internal project packages (highest priority)
        projectRoot + "/src/" + searchName + "/init.st",
        projectRoot + "/src/" + searchName + "/" + searchName + ".st",

        // Dependencies directory
        projectRoot + "/deps/" + searchName + "/src/init.st",
        projectRoot + "/deps/" + searchName + "/src/" + searchName + ".st",
        projectRoot + "/../deps/" + searchName + "/src/init.st",
        projectRoot + "/../deps/" + searchName + "/src/" + searchName + ".st",

        // External packages (git submodules)
        projectRoot + "/external/stratos-" + searchName + "/src/init.st",
        projectRoot + "/external/" + searchName + "/src/init.st",
        projectRoot + "/../external/stratos-" + searchName + "/src/init.st",
        projectRoot + "/../external/" + searchName + "/src/init.st",
        projectRoot + "/../../external/stratos-" + searchName + "/src/init.st",
        projectRoot + "/../../external/" + searchName + "/src/init.st",

        // Project std directory
        projectRoot + "/std/" + searchName + "/init.st",

        // Current directory (fallback)
        "std/" + searchName + "/init.st",
        "std/encoding/" + searchName + "/init.st",
        "std/net/" + searchName + "/init.st",
        "std/db/" + searchName + "/init.st",

        // Build directory
        "build/std/" + searchName + "/init.st",
        "build/std/encoding/" + searchName + "/init.st",
        "build/std/net/" + searchName + "/init.st",
        "build/std/db/" + searchName + "/init.st",

        // One level up (from samples/ or similar)
        "../std/" + searchName + "/init.st",
        "../std/encoding/" + searchName + "/init.st",
        "../std/net/" + searchName + "/init.st",
        "../std/db/" + searchName + "/init.st",
        "../build/std/" + searchName + "/init.st",
        "../build/std/encoding/" + searchName + "/init.st",
        "../build/std/net/" + searchName + "/init.st",
        "../build/std/db/" + searchName + "/init.st",
        "../interpreter/C++/build/std/" + searchName + "/init.st",
        "../interpreter/C++/build/std/encoding/" + searchName + "/init.st",
        "../interpreter/C++/build/std/net/" + searchName + "/init.st",

        // Two levels up
        "../../std/" + searchName + "/init.st",
        "../../std/encoding/" + searchName + "/init.st",
        "../../std/net/" + searchName + "/init.st",
        "../../std/db/" + searchName + "/init.st",
        "../../interpreter/C++/build/std/" + searchName + "/init.st",
        "../../interpreter/C++/build/std/encoding/" + searchName + "/init.st",
        "../../interpreter/C++/build/std/net/" + searchName + "/init.st",

        // Three levels up
        "../../../std/" + searchName + "/init.st",
        "../../../std/encoding/" + searchName + "/init.st",
        "../../../std/net/" + searchName + "/init.st",
        "../../../std/db/" + searchName + "/init.st"
    };

    // Add binary-relative std path (highest priority fallback)
    for (auto base = exeStdDirs.rbegin(); base != exeStdDirs.rend(); ++base) {
        std::vector<std::string> beside = {
            *base + "/" + searchName + "/init.st", *base + "/encoding/" + searchName + "/init.st",
            *base + "/net/" + searchName + "/init.st", *base + "/db/" + searchName + "/init.st"};
        searchPaths.insert(searchPaths.begin() + 6, beside.begin(), beside.end());
    }

    // STRATOS_STD names the directory that holds the std modules; it is tried before the
    // binary-relative and working-directory lookups (project packages still come first)
    if (const char* stdDir = std::getenv("STRATOS_STD"); stdDir && *stdDir) {
        std::string base(stdDir);
        std::vector<std::string> fromEnv = {
            base + "/" + searchName + "/init.st", base + "/encoding/" + searchName + "/init.st",
            base + "/net/" + searchName + "/init.st", base + "/db/" + searchName + "/init.st"};
        searchPaths.insert(searchPaths.begin() + 6, fromEnv.begin(), fromEnv.end());
    }

    std::string moduleFilePath;
    bool isUserModule = false;

    for (const auto& path : searchPaths) {
        if (fs::exists(path)) {
            moduleFilePath = path;
            // Check if this is a user-defined module (in src/ directory)
            isUserModule = path.starts_with("src/");
            break;
        }
    }

    // If no specific module file was found, check if module directory exists
    if (moduleFilePath.empty()) {
        std::string moduleDir = projectRoot + "/src/" + searchName;
        if (fs::exists(moduleDir) && fs::is_directory(moduleDir)) {
            moduleFilePath = moduleDir;
            isUserModule = true;
        }
    }

    if (moduleFilePath.empty()) {
        // Debug statements removed Module '" << moduleName << "' not found. Searched paths:" << std::endl;
        for (const auto& path : searchPaths) {
            std::cerr << "  - " << path << std::endl;
        }
        error("Could not find module '" + moduleName + "'. Searched in std directories.");
        incompleteModules.insert(moduleName.substr(moduleName.rfind('/') + 1));
        return;
    }

    // Debug statements removed Found module '" << moduleName << "' at: " << moduleFilePath << std::endl;

    // UPDATED: Now we parse ALL modules (std and user-defined) to support pure Stratos implementations
    // /* OLD BEHAVIOR - commented out to preserve history
    // // For built-in/native modules, just register the module name
    // if (!isUserModule) {
    //     // Module file exists - just register it
    //     // We don't parse the module file because:
    //     // 1. Native functions are implemented in C++ (NativeRegistry)
    //     // 2. Module files may use advanced syntax not yet fully supported
    //     // 3. We only need to know the module exists and is available
    //     // 4. Actual function validation happens during CallExpr analysis via NativeRegistry
    //
    //     // Register the module in the symbol table
    //     symbolTable.define(Symbol::Variable(moduleName, "module", false));
    //     return;
    // }
    // */

    // Register the module in the symbol table
    symbolTable.define(Symbol::Variable(moduleName, "module", false));

    // Parse all files in the module directory (both std and user-defined)
    // This enables pure Stratos implementations alongside native C++ functions
    std::vector<std::string> moduleFiles;

    // If moduleFilePath is a directory, scan for all .st files
    // Otherwise, it's a file and we also need to scan its directory
    fs::path modulePath(moduleFilePath);

    if (fs::is_directory(modulePath)) {
        // moduleFilePath is already the directory, scan it
        for (const auto& entry : fs::directory_iterator(modulePath)) {
            if (entry.path().extension() == ".st") {
                moduleFiles.push_back(entry.path().string());
            }
        }
    } else if (fs::is_regular_file(modulePath)) {
        // moduleFilePath is a specific file, scan its parent directory
        fs::path moduleDir = modulePath.parent_path();
        for (const auto& entry : fs::directory_iterator(moduleDir)) {
            if (entry.path().extension() == ".st") {
                moduleFiles.push_back(entry.path().string());
            }
        }
    } else {
        // Fallback: just use the file itself if it exists
        moduleFiles.push_back(moduleFilePath);
    }

    // Sort files to ensure consistent processing order (e.g., console.st before init.st)
    std::sort(moduleFiles.begin(), moduleFiles.end());

    // Parse and process each file in the module
    for (const auto& filePath : moduleFiles) {
        // Debug statements removed Processing module file: " << filePath << std::endl;
        std::ifstream file(filePath);
        if (!file.is_open()) {
            // Debug statements removed Failed to open file: " << filePath << std::endl;
            continue; // Skip files we can't open
        }
        loadImplementedList(filePath, moduleName.substr(moduleName.rfind('/') + 1));

        std::stringstream buffer;
        buffer << file.rdbuf();
        std::string source = buffer.str();

        try {
            // Lex and parse the module file
            Lexer lexer(source, filePath);
            std::vector<Token> tokens = lexer.scanTokens();

            Parser parser(tokens);
            std::vector<std::unique_ptr<Stmt>> statements = parser.parse();
            if (parser.hadError()) {
                // Its declarations are only partly known: do not judge calls into it
                incompleteModules.insert(moduleName.substr(moduleName.rfind('/') + 1));
            }

            // Two-pass processing like analyze() does:
            // First pass: Collect all function, class, and enum declarations
            for (size_t i = 0; i < statements.size(); ++i) {
                if (!statements[i]) continue;

                // Check for PackageDecl and process its contents
                if (auto* pkgDecl = dynamic_cast<PackageDecl*>(statements[i].get())) {
                    for (const auto& decl : pkgDecl->declarations) {
                        if (auto* funcDecl = dynamic_cast<FunctionDecl*>(decl.get())) {
                            noteModuleFunction(moduleName, *funcDecl);
                            std::vector<std::string> paramTypes;
                            for (const auto& param : funcDecl->parameters) {
                                paramTypes.push_back(param.type);
                            }
                            Symbol funcSymbol = Symbol::Function(funcDecl->name.lexeme, paramTypes, funcDecl->returnType, funcDecl->isPublic, funcDecl->isAsync, funcDecl->name.line, funcDecl->name.column, funcDecl->name.file);
                            if (!symbolTable.define(funcSymbol)) {
                                // Ignore redefinitions for now or handle gracefully
                            }
                        } else if (auto* classDecl = dynamic_cast<ClassDecl*>(decl.get())) {
                            symbolTable.define(Symbol::Class(classDecl->name.lexeme, classDecl->name.lexeme, false, classDecl->name.line, classDecl->name.column, classDecl->name.file));
                            noteClassShape(*classDecl);
                            stdClassModules[classDecl->name.lexeme] = moduleName.substr(moduleName.rfind('/') + 1);
                            // Register members
                            for (const auto& member : classDecl->methods) {
                                if (auto* func = dynamic_cast<FunctionDecl*>(member.get())) {
                                    std::vector<std::string> pTypes;
                                    for (const auto& p : func->parameters) pTypes.push_back(p.type);
                                    Symbol sym = Symbol::Function(func->name.lexeme, pTypes, func->returnType, func->isPublic, func->isAsync, func->name.line, func->name.column, func->name.file);
                                    classMembers[classDecl->name.lexeme][func->name.lexeme] = sym;
                                } else if (auto* var = dynamic_cast<VarDecl*>(member.get())) {
                                    Symbol sym = Symbol::Variable(var->name.lexeme, var->typeName, var->isMutable, var->isPublic, var->name.line, var->name.column, var->name.file);
                                    classMembers[classDecl->name.lexeme][var->name.lexeme] = sym;
                                }
                            }
                        } else if (auto* enumDecl = dynamic_cast<EnumDecl*>(decl.get())) {
                            noteEnum(*enumDecl);
                            if (symbolTable.define(Symbol::Class(enumDecl->name.lexeme, enumDecl->name.lexeme, false, enumDecl->name.line, enumDecl->name.column, enumDecl->name.file))) {
                                // Success
                            }
                            for (const auto& value : enumDecl->values) {
                                std::string fullName = enumDecl->name.lexeme + "." + value.lexeme;
                                symbolTable.define(Symbol::Variable(fullName, enumDecl->name.lexeme, false, false, value.line, value.column, filePath));
                            }
                        } else if (auto* typeAlias = dynamic_cast<TypeAliasDecl*>(decl.get())) {
                            // Register type alias as a class/type mapping
                            symbolTable.define(Symbol::Class(typeAlias->name.lexeme, typeAlias->aliasedType, false,
                                                            typeAlias->name.line, typeAlias->name.column, typeAlias->name.file));
                        }
                    }
                    continue;
                }

                // Only process declarations, not their bodies
                if (auto* funcDecl = dynamic_cast<FunctionDecl*>(statements[i].get())) {
                    noteModuleFunction(moduleName, *funcDecl);
                    std::vector<std::string> paramTypes;
                    for (const auto& param : funcDecl->parameters) {
                        paramTypes.push_back(param.type);
                    }
                    Symbol funcSymbol = Symbol::Function(funcDecl->name.lexeme, paramTypes, funcDecl->returnType, funcDecl->isPublic, funcDecl->isAsync, funcDecl->name.line, funcDecl->name.column, funcDecl->name.file);
                    if (!symbolTable.define(funcSymbol)) {
                        auto existing = symbolTable.resolve(funcDecl->name.lexeme);
                        std::string loc = "";
                        if (existing) {
                            if (existing->line > 0) {
                                std::filesystem::path p(existing->file.empty() ? "" : existing->file);
                                std::string fileName = p.filename().string();
                                loc = " (previously defined at ";
                                if (!fileName.empty()) {
                                    loc += fileName + ":";
                                }
                                loc += std::to_string(existing->line) + ":" + std::to_string(existing->column) + ")";
                            } else if (!existing->file.empty()) {
                                std::filesystem::path p(existing->file);
                                loc = " (previously defined in " + p.filename().string() + ")";
                            }
                        }
                        error(funcDecl->name, "Function '" + funcDecl->name.lexeme + "' is already defined." + loc);
                    }
                } else if (auto* classDecl = dynamic_cast<ClassDecl*>(statements[i].get())) {
                    // Debug statements removed Registering class '" << classDecl->name.lexeme << "' from file: " << filePath << std::endl;
                    if (!symbolTable.define(Symbol::Class(classDecl->name.lexeme, classDecl->name.lexeme, false, classDecl->name.line, classDecl->name.column, classDecl->name.file))) {
                        auto existing = symbolTable.resolve(classDecl->name.lexeme);
                        std::string loc = "";
                        if (existing) {
                            if (existing->line > 0) {
                                std::filesystem::path p(existing->file.empty() ? "" : existing->file);
                                std::string fileName = p.filename().string();
                                loc = " (previously defined at ";
                                if (!fileName.empty()) {
                                    loc += fileName + ":";
                                }
                                loc += std::to_string(existing->line) + ":" + std::to_string(existing->column) + ")";
                            } else if (!existing->file.empty()) {
                                std::filesystem::path p(existing->file);
                                loc = " (previously defined in " + p.filename().string() + ")";
                            }
                        }
                        error(classDecl->name, "Class '" + classDecl->name.lexeme + "' is already defined." + loc);
                    } else {
                        // Debug statements removed Successfully registered class '" << classDecl->name.lexeme << "'" << std::endl;
                    }
                    noteClassShape(*classDecl);
                    stdClassModules[classDecl->name.lexeme] = moduleName.substr(moduleName.rfind('/') + 1);
                    // Register members
                    for (const auto& member : classDecl->methods) {
                        if (auto* func = dynamic_cast<FunctionDecl*>(member.get())) {
                            std::vector<std::string> pTypes;
                            for (const auto& p : func->parameters) pTypes.push_back(p.type);
                            Symbol sym = Symbol::Function(func->name.lexeme, pTypes, func->returnType, func->isPublic, func->isAsync, func->name.line, func->name.column, func->name.file);
                            classMembers[classDecl->name.lexeme][func->name.lexeme] = sym;
                            // std::cout << "DEBUG: Registered method " << classDecl->name.lexeme << "." << func->name.lexeme << " return=" << func->returnType << std::endl;
                        } else if (auto* var = dynamic_cast<VarDecl*>(member.get())) {
                            Symbol sym = Symbol::Variable(var->name.lexeme, var->typeName, var->isMutable, var->isPublic, var->name.line, var->name.column, var->name.file);
                            classMembers[classDecl->name.lexeme][var->name.lexeme] = sym;
                            // std::cout << "DEBUG: Registered field " << classDecl->name.lexeme << "." << var->name.lexeme << " type=" << var->typeName << std::endl;
                        }
                    }
                } else if (auto* enumDecl = dynamic_cast<EnumDecl*>(statements[i].get())) {
                    noteEnum(*enumDecl);
                    if (!symbolTable.define(Symbol::Class(enumDecl->name.lexeme, enumDecl->name.lexeme, false, enumDecl->name.line, enumDecl->name.column, enumDecl->name.file))) {
                        auto existing = symbolTable.resolve(enumDecl->name.lexeme);
                        std::string loc = "";
                        if (existing) {
                            if (existing->line > 0) {
                                std::filesystem::path p(existing->file.empty() ? "" : existing->file);
                                std::string fileName = p.filename().string();
                                loc = " (previously defined at ";
                                if (!fileName.empty()) {
                                    loc += fileName + ":";
                                }
                                loc += std::to_string(existing->line) + ":" + std::to_string(existing->column) + ")";
                            } else if (!existing->file.empty()) {
                                std::filesystem::path p(existing->file);
                                loc = " (previously defined in " + p.filename().string() + ")";
                            }
                        }
                        error(enumDecl->name, "Enum '" + enumDecl->name.lexeme + "' is already defined." + loc);
                    }
                    // Also register enum values in first pass
                    for (const auto& value : enumDecl->values) {
                        std::string fullName = enumDecl->name.lexeme + "." + value.lexeme;
                        symbolTable.define(Symbol::Variable(fullName, enumDecl->name.lexeme, false, false, value.line, value.column, filePath));
                    }
                } else if (auto* typeAlias = dynamic_cast<TypeAliasDecl*>(statements[i].get())) {
                    // Register type alias as a class/type mapping
                    symbolTable.define(Symbol::Class(typeAlias->name.lexeme, typeAlias->aliasedType, false,
                                                    typeAlias->name.line, typeAlias->name.column, typeAlias->name.file));
                }
            }

            // Second pass: Process all statements including bodies
            std::string outerModule = loadingModule;
            loadingModule = moduleName.substr(moduleName.rfind('/') + 1);
            for (const auto& stmt : statements) {
                if (stmt) {
                    stmt->accept(*this);
                }
            }
            loadingModule = outerModule;
        } catch (const std::exception& e) {
            error("Error loading module '" + moduleName + "' from " + filePath + ": " + e.what());
        }
    }
}

std::string SemanticAnalyzer::inferType(Expr* expr) {
    // Infer the type of an expression
    if (auto* literal = dynamic_cast<LiteralExpr*>(expr)) {
        if (literal->type == TokenType::NUMBER) {
            // Check if it's a double (has decimal point) or int
            if (isFloatLiteral(literal->value)) {
                return "double";
            } else {
                return "int";
            }
        } else if (literal->type == TokenType::STRING) {
            return "string";
        } else if (literal->type == TokenType::TRUE || literal->type == TokenType::FALSE) {
            return "bool";
        }
    } else if (auto* varExpr = dynamic_cast<VariableExpr*>(expr)) {
        // Look up variable type from symbol table
        auto symbolOpt = symbolTable.resolve(varExpr->name.lexeme);
        if (symbolOpt) {
            return symbolOpt->type;
        }
    } else if (auto* binary = dynamic_cast<BinaryExpr*>(expr)) {
        // Comparisons and logical operators always produce a bool
        switch (binary->op.type) {
            case TokenType::EQUAL_EQUAL: case TokenType::BANG_EQUAL:
            case TokenType::LESS: case TokenType::LESS_EQUAL:
            case TokenType::GREATER: case TokenType::GREATER_EQUAL:
            case TokenType::AND: case TokenType::OR:
                return "bool";
            default:
                break;
        }

        std::string leftType = inferType(binary->left.get());
        
        if (binary->op.type == TokenType::DOT) {
            // Strip module prefix for lookup: "io.Error" -> "Error"
            std::string baseType = leftType;
            size_t dotPos = baseType.rfind('.');
            if (dotPos != std::string::npos) {
                baseType = baseType.substr(dotPos + 1);
            }

            // Check lookup for fields
             if (classMembers.find(baseType) != classMembers.end()) {
                 if (auto* rightVar = dynamic_cast<VariableExpr*>(binary->right.get())) {
                      std::string name = rightVar->name.lexeme;
                      if (classMembers[baseType].count(name)) {
                          // std::cout << "DEBUG: Inferred member " << baseType << "." << name << " -> " << classMembers[baseType][name].type << std::endl;
                          return classMembers[baseType][name].type; // For fields and methods (return type)
                      }
                 }
            }

            if (leftType.find("Array<") == 0 || leftType == "Array") {
                if (auto* rightVar = dynamic_cast<VariableExpr*>(binary->right.get())) {
                    std::string memberName = rightVar->name.lexeme;
                    if (memberName == "length") return "int";
                    if (memberName == "add") return "void"; // Add typically returns void or the element
                }
            }
        }

        // Infer type from binary operation
        std::string rightType = inferType(binary->right.get());

        // If either side is double, result is double
        if (leftType == "double" || rightType == "double") {
            return "double";
        }
        // If both are int, result is int
        if (leftType == "int" && rightType == "int") {
            return "int";
        }
        // String concatenation
        if (leftType == "string" || rightType == "string") {
            return "string";
        }
    } else if (auto* callExpr = dynamic_cast<CallExpr*>(expr)) {
        // Check for Array constructor
        if (auto* varExpr = dynamic_cast<VariableExpr*>(callExpr->callee.get())) {
            if (varExpr->name.lexeme == "Array") {
                 return "Array";
            }
            
            // Handle simple function call (local or prelude)
            auto symbolOpt = symbolTable.resolve(varExpr->name.lexeme);
            if (symbolOpt) {
                if (symbolOpt->kind == SymbolKind::FUNCTION) {
                    return symbolOpt->returnType;
                }
                // If it's a variable (like a callback), check if it's a generic Function type
                if (symbolOpt->type.find("Function<") == 0 && symbolOpt->type.back() == '>') {
                     return symbolOpt->type.substr(9, symbolOpt->type.length() - 10);
                }
                return symbolOpt->type;
            }
        }

        // Try to infer return type from function signature
        if (auto* binExpr = dynamic_cast<BinaryExpr*>(callExpr->callee.get())) {
            if (binExpr->op.type == TokenType::DOT) {
                // Check if it's a method call on an object
                std::string leftType = inferType(binExpr->left.get());
                if (auto* rightVar = dynamic_cast<VariableExpr*>(binExpr->right.get())) {
                    std::string methodName = rightVar->name.lexeme;

                    // Strip generics
                    std::string baseType = leftType;
                    size_t paramStart = baseType.find('<');
                    if (paramStart != std::string::npos) {
                        baseType = baseType.substr(0, paramStart);
                    }

                    // Strip module prefix for lookup: "io.Error" -> "Error"
                    size_t dotPos = baseType.rfind('.');
                    if (dotPos != std::string::npos) {
                        baseType = baseType.substr(dotPos + 1);
                    }

                    // Check class members
                    if (classMembers.find(baseType) != classMembers.end()) {
                        auto& members = classMembers[baseType];
                        if (members.find(methodName) != members.end()) {
                            std::string returnType = members[methodName].returnType;

                            // Handle generic type extraction for Result<T, E> and Optional<T>
                            if (returnType == "any" || returnType == "T" || returnType == "E") {
                                // Extract generic parameters from leftType (e.g., "Result<string, Error>")
                                size_t openBracket = leftType.find('<');
                                size_t closeBracket = leftType.rfind('>');

                                if (openBracket != std::string::npos && closeBracket != std::string::npos) {
                                    std::string genericParams = leftType.substr(openBracket + 1, closeBracket - openBracket - 1);

                                    if (baseType == "Result") {
                                        // Result<T, E> - find comma separator (handling nested generics)
                                        int depth = 0;
                                        size_t commaPos = std::string::npos;
                                        for (size_t i = 0; i < genericParams.size(); i++) {
                                            if (genericParams[i] == '<') depth++;
                                            else if (genericParams[i] == '>') depth--;
                                            else if (genericParams[i] == ',' && depth == 0) {
                                                commaPos = i;
                                                break;
                                            }
                                        }

                                        if (commaPos != std::string::npos) {
                                            std::string typeT = genericParams.substr(0, commaPos);
                                            std::string typeE = genericParams.substr(commaPos + 1);
                                            // Trim whitespace
                                            while (!typeT.empty() && typeT.back() == ' ') typeT.pop_back();
                                            while (!typeE.empty() && typeE.front() == ' ') typeE.erase(0, 1);

                                            if (methodName == "unwrap" || methodName == "unwrapOr") {
                                                return typeT;
                                            } else if (methodName == "err") {
                                                return typeE;
                                            }
                                        }
                                    } else if (baseType == "Optional") {
                                        // Optional<T> - single generic parameter
                                        if (methodName == "unwrap" || methodName == "unwrapOr") {
                                            return genericParams;
                                        }
                                    }
                                }
                            }

                            return returnType;
                        } else {
                            // std::cout << "DEBUG: Method " << methodName << " not found in class " << baseType << ". Available: ";
                            // for (const auto& kv : members) std::cout << kv.first << " ";
                            // std::cout << std::endl;
                        }
                    } else {
                         // std::cout << "DEBUG: Class " << baseType << " not found. Available: ";
                         // for (const auto& kv : classMembers) std::cout << kv.first << " ";
                         // std::cout << std::endl;
                    }

                    // Check generic symbols (e.g. module functions)
                    if (leftType == "module") {
                         auto sym = symbolTable.resolve(methodName);
                         if (sym && sym->kind == SymbolKind::FUNCTION) {
                             return sym->returnType;
                         }
                    }


                     
                     if (leftType == "string") {
                         if (methodName == "split") return "Array<string>";
                         if (methodName == "length") return "int";
                         if (methodName == "repeat") return "string";
                         if (methodName == "trim" || methodName == "trimLeft" || methodName == "trimRight" || 
                             methodName == "trimPrefix" || methodName == "trimSuffix") return "string";
                         if (methodName == "toUpper" || methodName == "toLower" || methodName == "toTitle") return "string";
                         if (methodName == "startsWith" || methodName == "endsWith") return "bool";
                     }
                     if (leftType.find("Array") == 0 || leftType == "array") {
                         if (methodName == "length") return "int";
                         if (methodName == "join") return "string";
                         if (methodName == "isEmpty") return "bool";
                         if (methodName == "contains") return "bool";
                         if (methodName == "indexOf") return "int";
                         // For first/last/get, we should return the element type, but we don't track generics well yet.
                         // For Array<string>, element is string.
                         if (methodName == "first" || methodName == "last" || methodName == "get") {
                             if (leftType.find("Array<") == 0 && leftType.back() == '>') {
                                 return leftType.substr(6, leftType.length() - 7);
                             }
                             return "any";
                         }
                         if (methodName == "reverse" || methodName == "clear") return leftType;
                     }
                }

                if (auto* leftVar = dynamic_cast<VariableExpr*>(binExpr->left.get())) {
                    if (auto* rightVar = dynamic_cast<VariableExpr*>(binExpr->right.get())) {
                        std::string moduleName = leftVar->name.lexeme;
                        std::string functionName = rightVar->name.lexeme;

                        // Enum variant constructor: Color.Custom(1, 2, 3) has the enum's type
                        if (auto variantSym = symbolTable.resolve(leftVar->name.lexeme + "." + functionName)) {
                            if (variantSym->kind == SymbolKind::VARIABLE) {
                                return variantSym->type;
                            }
                        }

                        auto& registry = NativeRegistry::getInstance();
                        if (registry.hasSignature(moduleName, functionName)) {
                            auto signature = registry.getSignature(moduleName, functionName);
                            return signature.returnType;
                        }
                    }
                }

            }
        }
    } 
    
    if (auto* castExpr = dynamic_cast<CastExpr*>(expr)) {
        return castExpr->typeToken.lexeme;
    }

    if (auto* structExpr = dynamic_cast<StructInitExpr*>(expr)) {
        return structExpr->name.lexeme;
    }

    if (auto* structExpr = dynamic_cast<StructInitExpr*>(expr)) {
        return structExpr->name.lexeme;
    }

    if (auto* whenExpr = dynamic_cast<WhenExpr*>(expr)) {
        // Attempt to infer type from first case body if possible
        // This is tricky without fully analyzing return paths
        return "any";
    }

    return "unknown";
}

void SemanticAnalyzer::visit(StructInitExpr& expr) {
    // Check for GC-style struct instantiation when GC is disabled
    if (!memoryConfig.gcEnabled) {
        checkGCSyntax(expr.name, expr.name.lexeme);
        return; // Don't continue processing - error was emitted
    }

    // 1. Verify struct existence
    // Since we don't have full type checking on structs yet, we just check if it's available in symbol table if possible
    // But struct definitions are treated as ClassDecl which might be in classes map in Interpreter,
    // Here in SemanticAnalyzer we track symbols.

    // 2. Analyze fields
    for (const auto& field : expr.fields) {
        field.second->accept(*this);
        // lastExprType is set by visit
    }

    // 3. A struct literal names every field of the struct, and nothing else
    auto shape = classShapes.find(expr.name.lexeme);
    if (shape != classShapes.end() && shape->second.isStruct && !shape->second.ambiguous) {
        const auto& declared = shape->second.fields;
        for (const auto& field : expr.fields) {
            if (std::find(declared.begin(), declared.end(), field.first) == declared.end()) {
                error(expr.name, "Struct '" + expr.name.lexeme + "' has no field '" + field.first + "'.");
            }
        }
        for (const auto& name : declared) {
            bool given = false;
            for (const auto& field : expr.fields) given = given || field.first == name;
            if (!given) {
                error(expr.name, "Missing field '" + name + "' in the initialiser of struct '" + expr.name.lexeme + "'.");
            }
        }
    }

    lastExprType = expr.name.lexeme; // Tentative type name
}

} // namespace stratos
