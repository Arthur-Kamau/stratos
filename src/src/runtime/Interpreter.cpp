#include <limits>
#include "stratos/Interpreter.h"
#include <csignal>
#include <optional>
#include <unordered_set>
#ifndef _WIN32
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <poll.h>
#endif
#include <openssl/evp.h>
#include <openssl/hmac.h>
#include <cstring>
#include <random>
#ifndef _WIN32
#include <sys/wait.h>
#include <unistd.h>
#endif
#include "stratos/Lexer.h"
#include "stratos/Parser.h"
#include "stratos/MemoryProfiler.h"
#include "stratos/HttpServer.h"
#include "stratos/DebugEngine.h"
#include "stratos/Profiler.h"
#include <iostream>
#include <cmath>
#include <fstream>
#include <sstream>
#include <filesystem>
#include <chrono>
#include <thread>

namespace stratos {

static std::vector<RuntimeValue>& channelQueue(const std::shared_ptr<ClassInstance>& channel);

Interpreter::Interpreter() : Interpreter("") {}

Interpreter::Interpreter(const std::string& root) : projectRoot(root) {
    // Create global environment with shared_ptr for automatic lifetime management
    globalEnv = std::make_shared<Environment>();
    currentEnv = globalEnv;

    // The creating thread interprets first; see "Threads" below
    lockInterpreter();

    // `nil` and `null` are the absent value (same as None)
    globalEnv->define("nil", RuntimeValue());
    globalEnv->define("null", RuntimeValue());

    // Note: Prelude functions (print, println, etc.) are available without 'use'
    // All other modules including 'maps' require explicit 'use' statement

    // Connect MemoryProfiler with GC
    MemoryProfiler::instance().setGarbageCollector(&gc);
}

Interpreter::~Interpreter() {
    // Ensure all threads are properly cleaned up
    cleanup();
    if (holdsInterpreterLock()) unlockInterpreter();
}

void Interpreter::execute(std::vector<std::unique_ptr<Stmt>>&& statements) {
    // Move statements into interpreter for ownership
    for (auto& stmt : statements) {
        mainStatements.push_back(std::move(stmt));
    }

    // Execute the stored statements
    for (const auto& stmt : mainStatements) {
        if (stmt) {
            stmt->accept(*this);
            // Periodically collect garbage to handle cycles
            maybeCollectGarbage();
        }
    }
}

void Interpreter::cleanup() {
    // Guard against double cleanup
    if (workerPools.empty() && goroutines.empty() && currentEnv == globalEnv) {
        return;
    }

    // First, shut down all worker pools
    for (auto& pool : workerPools) {
        {
            std::lock_guard<std::mutex> lock(pool->poolMutex);
            pool->closed = true;
        }
        pool->jobAvailable.notify_all();
        runUnlocked([&]() {
            for (auto& worker : pool->workers) {
                if (worker.joinable()) {
                    worker.join();
                }
            }
        });
    }

    // Join all goroutines
    joinAllGoroutines();
    workerPools.clear();

    // Reset to global environment - local scopes will be automatically freed
    // when no closures hold references to them (shared_ptr reference counting)
    currentEnv = globalEnv;

    // Run GC BEFORE clearing global environment
    // This allows GC to detect cycles while objects still exist
    std::vector<RuntimeValue> roots;
    collectRoots(roots);

    // Measure GC pause time
    auto start = std::chrono::high_resolution_clock::now();
    size_t collected = gc.collect(roots);
    auto end = std::chrono::high_resolution_clock::now();

    double pauseMs = std::chrono::duration<double, std::milli>(end - start).count();

    // Report to MemoryProfiler
    MemoryProfiler::instance().recordCollection(pauseMs, collected, collected);

    // Optional: Report cycles broken
    if (collected > 0) {
        std::cerr << "[GC] Broke " << collected << " circular reference(s) in "
                  << pauseMs << "ms\n";
    }

    // Clear global environment variables after GC
    // This allows refcount cleanup to work on non-cyclic objects
    currentEnv->variables.clear();
}

void Interpreter::enterScope() {
    auto newEnv = std::make_shared<Environment>();
    newEnv->parent = currentEnv;
    currentEnv = newEnv;
}

void Interpreter::exitScope() {
    if (currentEnv->parent) {
        currentEnv = currentEnv->parent;
    }
}

// The call stack of Stratos functions on this thread, kept for the trace an uncaught
// error prints. A frame names its function and the file that declares it; the line being
// executed in it is the line of the call that entered the frame above (or, for the
// innermost, the line last executed).
namespace {
struct StackFrame {
    std::string function;
    const std::string* file; // Token text of the AST, which lives as long as the program
    int callerLine;          // The line the caller was at
};
struct ErrorTrace {
    std::string what;
    std::vector<std::pair<std::string, int>> frames; // "name (file", line
    size_t omitted = 0;
};
thread_local std::vector<StackFrame> callFrames;
thread_local int currentLine = 0;
thread_local ErrorTrace lastErrorTrace;

struct FrameGuard {
    FrameGuard(std::string function, const std::string* file) {
        callFrames.push_back({std::move(function), file, currentLine});
    }
    ~FrameGuard() {
        currentLine = callFrames.back().callerLine;
        callFrames.pop_back();
    }
    FrameGuard(const FrameGuard&) = delete;
    FrameGuard& operator=(const FrameGuard&) = delete;
};

// Remembers where the error with this message is raised
void noteErrorSite(const std::string& what) {
    const size_t kMaxFrames = 24;
    lastErrorTrace.what = what;
    lastErrorTrace.frames.clear();
    lastErrorTrace.omitted = callFrames.size() > kMaxFrames ? callFrames.size() - kMaxFrames : 0;
    int line = currentLine;
    for (size_t i = callFrames.size(); i > 0 && lastErrorTrace.frames.size() < kMaxFrames; --i) {
        const StackFrame& frame = callFrames[i - 1];
        std::string where = frame.function;
        if (frame.file && !frame.file->empty()) {
            where += " (" + std::filesystem::path(*frame.file).filename().string();
        }
        lastErrorTrace.frames.emplace_back(std::move(where), line);
        line = frame.callerLine;
    }
}
} // namespace

std::string Interpreter::errorTraceFor(const std::string& what) {
    if (lastErrorTrace.what != what || lastErrorTrace.frames.size() < 2) return ""; // main alone says nothing
    std::string text;
    for (const auto& [where, line] : lastErrorTrace.frames) {
        text += "  at " + where;
        bool hasFile = where.find(" (") != std::string::npos;
        if (line > 0) text += (hasFile ? ":" : " (line ") + std::to_string(line);
        if (hasFile || line > 0) text += ")";
        text += "\n";
    }
    if (lastErrorTrace.omitted > 0) text += "  ... " + std::to_string(lastErrorTrace.omitted) + " more\n";
    return text;
}

void Interpreter::error(const std::string& message) {
    std::string what = "Runtime error: " + message;
    noteErrorSite(what);
    throw std::runtime_error(what);
}

// --- Debug Engine Integration ---

void Interpreter::setDebugEngine(DebugEngine* engine) {
    debugEngine_ = engine;
    if (debugEngine_) {
        // Set up variable provider
        debugEngine_->setVariableProvider([this](int frameDepth) -> std::vector<VariableInfo> {
            std::vector<VariableInfo> vars;
            auto env = currentEnv;
            // Walk up the environment chain by frameDepth
            for (int i = 0; i < frameDepth && env && env->parent; ++i) {
                env = env->parent;
            }
            if (env) {
                for (const auto& [name, val] : env->variables) {
                    VariableInfo vi;
                    vi.name = name;
                    vi.type = val.type;
                    // Convert value to string representation
                    if (val.type == "int") {
                        try { vi.value = std::to_string(val.asInt()); } catch (...) { vi.value = "?"; }
                    } else if (val.type == "double") {
                        try { vi.value = std::to_string(val.asDouble()); } catch (...) { vi.value = "?"; }
                    } else if (val.type == "string") {
                        try { vi.value = "\"" + val.asString() + "\""; } catch (...) { vi.value = "?"; }
                    } else if (val.type == "bool") {
                        try { vi.value = val.asBool() ? "true" : "false"; } catch (...) { vi.value = "?"; }
                    } else if (val.type == "char") {
                        try { vi.value = std::string("'") + val.asChar() + "'"; } catch (...) { vi.value = "?"; }
                    } else if (val.type == "void") {
                        vi.value = "void";
                    } else if (val.type == "object") {
                        try {
                            auto obj = val.asObject();
                            vi.value = "<" + obj->className + ">";
                        } catch (...) { vi.value = "<object>"; }
                    } else {
                        vi.value = "<" + val.type + ">";
                    }
                    vars.push_back(vi);
                }
            }
            return vars;
        });

        // Set up expression evaluator
        debugEngine_->setExpressionEvaluator([this](const std::string& expr, int) -> std::string {
            try {
                // Simple variable lookup
                auto val = currentEnv->get(expr);
                if (val.type == "int") return std::to_string(val.asInt());
                if (val.type == "double") return std::to_string(val.asDouble());
                if (val.type == "string") return "\"" + val.asString() + "\"";
                if (val.type == "bool") return val.asBool() ? "true" : "false";
                return "<" + val.type + ">";
            } catch (...) {
                return "\"<could not evaluate>\"";
            }
        });
    }
}

DebugEngine* Interpreter::getDebugEngine() const {
    return debugEngine_;
}

void Interpreter::checkDebugBreak(const std::string& file, int line) {
    if (debugEngine_ && debugEngine_->isEnabled()) {
        debugEngine_->checkBreak(file, line);
    }
}

// --- Expression Visitors ---

static std::any runtimeValueToAny(const RuntimeValue& v);
static bool onlyReads(Expr* expr);
static RuntimeValue* containerSlot(Interpreter::Environment& env, Expr* object);

void Interpreter::visit(BinaryExpr& expr) {
    evaluateBinary(expr);
    // `a.b` where the checker saw that the Optional holds a value: the value inside
    if (expr.narrowed) unwrapPresent(lastValue);
}

void Interpreter::evaluateBinary(BinaryExpr& expr) {
    if (expr.op.line > 0) currentLine = expr.op.line;
    // Assignment and compound assignment. `a op= b` computes `a op b` with the same
    // rules as the binary operator, then stores the result in a. `i++` / `i--` arrive
    // here with the literal 1 as right operand.
    TokenType baseOp = TokenType::ERROR;
    switch (expr.op.type) {
        case TokenType::PLUS_EQUAL: case TokenType::PLUS_PLUS: baseOp = TokenType::PLUS; break;
        case TokenType::MINUS_EQUAL: case TokenType::MINUS_MINUS: baseOp = TokenType::MINUS; break;
        case TokenType::STAR_EQUAL: baseOp = TokenType::STAR; break;
        case TokenType::SLASH_EQUAL: baseOp = TokenType::SLASH; break;
        case TokenType::PERCENT_EQUAL: baseOp = TokenType::PERCENT; break;
        default: break;
    }
    if (expr.op.type == TokenType::EQUAL || baseOp != TokenType::ERROR) {
        // For a[i], evaluate the container and the index once, so `a[next()] += 1`
        // calls next() once.
        if (auto* indexExpr = dynamic_cast<IndexExpr*>(expr.left.get())) {
            // xs[i] = v and m[key] = v on a variable, with an index and a value that only
            // read: stored where the array or map lives. The general path below copies the
            // container out of the variable and back in, for the same result.
            if (baseOp == TokenType::ERROR && onlyReads(indexExpr->index.get()) && onlyReads(expr.right.get())) {
                if (RuntimeValue* slot = containerSlot(*currentEnv, indexExpr->object.get())) {
                    indexExpr->index->accept(*this);
                    RuntimeValue index = lastValue;
                    expr.right->accept(*this);
                    RuntimeValue value = lastValue;
                    storeElement(*slot, index, value);
                    lastValue = value;
                    return;
                }
            }
            indexExpr->object->accept(*this);
            RuntimeValue container = lastValue;
            indexExpr->index->accept(*this);
            RuntimeValue index = lastValue;
            RuntimeValue value;
            if (baseOp == TokenType::ERROR) {
                expr.right->accept(*this);
                value = lastValue;
            } else {
                indexInto(container, index);
                RuntimeValue current = lastValue;
                expr.right->accept(*this);
                value = applyBinaryOperator(baseOp, current, lastValue);
            }
            storeElement(container, index, value);
            // Arrays and maps are values: write the updated container back to where it lives.
            // Class instances are shared, so the field update above is already visible.
            if (container.type != "object") assignTo(indexExpr->object.get(), container);
            lastValue = value;
            return;
        }

        RuntimeValue value;
        if (baseOp == TokenType::ERROR) {
            expr.right->accept(*this);
            value = lastValue;
        } else {
            expr.left->accept(*this);
            RuntimeValue current = lastValue;
            expr.right->accept(*this);
            value = applyBinaryOperator(baseOp, current, lastValue);
        }
        assignTo(expr.left.get(), value);
        lastValue = value;
        return;
    }

    // Special handling for DOT operator - don't evaluate right side as a variable
    if (expr.op.type == TokenType::DOT) {
        // Check for enum value access FIRST (e.g., Color.RED)
        // Don't evaluate left side yet, as enum names aren't variables
        if (auto* leftVar = dynamic_cast<VariableExpr*>(expr.left.get())) {
            if (auto* rightVar = dynamic_cast<VariableExpr*>(expr.right.get())) {
                std::string enumName = leftVar->name.lexeme;
                std::string valueName = rightVar->name.lexeme;
                std::string fullName = enumName + "." + valueName;

                // An enum value is held under its full name; anything else is evaluated normally
                if (RuntimeValue* enumValue = currentEnv->find(fullName)) {
                    lastValue = *enumValue;
                    return;
                }
            }
        }

        // The same through the module that declares the enum: os.Platform.LINUX
        if (auto* qualified = dynamic_cast<BinaryExpr*>(expr.left.get())) {
            auto* moduleVar = dynamic_cast<VariableExpr*>(qualified->left.get());
            auto* enumVar = dynamic_cast<VariableExpr*>(qualified->right.get());
            auto* valueVar = dynamic_cast<VariableExpr*>(expr.right.get());
            if (qualified->op.type == TokenType::DOT && moduleVar && enumVar && valueVar) {
                RuntimeValue* module = currentEnv->find(moduleVar->name.lexeme);
                RuntimeValue* value = currentEnv->find(enumVar->name.lexeme + "." + valueVar->name.lexeme);
                if (module && module->type == "module" && value) {
                    lastValue = *value;
                    return;
                }
            }
        }

        // Evaluate left side for other DOT access patterns
        expr.left->accept(*this);
        RuntimeValue left = lastValue;
        if (auto* memberName = dynamic_cast<VariableExpr*>(expr.right.get())) {
            seeThroughOptional(left, memberName->name.lexeme);
        }

        // Member access for objects
        if (left.type == "object") {
            auto instance = left.asObject();
            if (auto* rightVar = dynamic_cast<VariableExpr*>(expr.right.get())) {
                std::string memberName = rightVar->name.lexeme;

                // Check if it's a field
                if (instance->fields.count(memberName)) {
                    lastValue = instance->fields[memberName];
                    return;
                }
                // A method named without calling it: a function value bound to the instance
                std::string ownerClass;
                if (FunctionDecl* method = findMethod(instance->className, memberName, &ownerClass)) {
                    auto closure = std::make_shared<Closure>();
                    closure->body = nullptr;
                    closure->method = method;
                    closure->receiver = instance;
                    closure->functionName = memberName;
                    closure->moduleName = ownerClass;
                    lastValue = RuntimeValue(std::any(closure), "function");
                    return;
                }
                error("Undefined field '" + memberName + "' on " +
                      (instance->className.empty() ? std::string("object") : instance->className));
            }
        }

        // Member access for module.constant or module.property
        if (left.type == "module") {
            if (auto* leftVar = dynamic_cast<VariableExpr*>(expr.left.get())) {
                if (auto* rightVar = dynamic_cast<VariableExpr*>(expr.right.get())) {
                    std::string moduleName = leftVar->name.lexeme;
                    std::string memberName = rightVar->name.lexeme;

                    // A value the module declares with val/var (regex.EMAIL_PATTERN)
                    auto declared = moduleVariables.find(moduleName);
                    if (declared != moduleVariables.end() && declared->second.count(memberName)) {
                        if (RuntimeValue* held = globalEnv->find(memberName)) {
                            lastValue = *held;
                            return;
                        }
                    }

                    // Try to call as a zero-parameter native function (for constants like PI, E)
                    std::vector<RuntimeValue> emptyArgs;
                    try {
                        lastValue = evaluateNativeCall(moduleName, memberName, emptyArgs);
                        return;
                    } catch (...) {
                        error("Undefined property: " + moduleName + "." + memberName);
                    }
                }
            }
        }
        if (auto* rightVar = dynamic_cast<VariableExpr*>(expr.right.get())) {
            error("Cannot read '" + rightVar->name.lexeme + "' of " +
                  (left.type == "void" ? std::string("None") : "a value of type " + left.type));
        }
        return;
    }

    // Handle logical operators with short-circuit evaluation
    if (expr.op.type == TokenType::AND) {
        expr.left->accept(*this);
        RuntimeValue left = lastValue;

        // Short-circuit: if left is false, don't evaluate right
        if (!isTruthy(left)) {
            lastValue = RuntimeValue(std::any(false), "bool");
            return;
        }

        expr.right->accept(*this);
        RuntimeValue right = lastValue;
        lastValue = RuntimeValue(std::any(isTruthy(right)), "bool");
        return;
    }

    if (expr.op.type == TokenType::OR) {
        expr.left->accept(*this);
        RuntimeValue left = lastValue;

        // Short-circuit: if left is true, don't evaluate right
        if (isTruthy(left)) {
            lastValue = RuntimeValue(std::any(true), "bool");
            return;
        }

        expr.right->accept(*this);
        RuntimeValue right = lastValue;
        lastValue = RuntimeValue(std::any(isTruthy(right)), "bool");
        return;
    }

    // Pipe: `x |> f` is f(x), and `x |> f(a, b)` is f(x, a, b).
    if (expr.op.type == TokenType::PIPE) {
        expr.left->accept(*this);
        std::vector<RuntimeValue> args{lastValue};

        Expr* target = expr.right.get();
        if (auto* call = dynamic_cast<CallExpr*>(target)) {
            for (auto& argument : call->arguments) {
                argument->accept(*this);
                args.push_back(lastValue);
            }
            target = call->callee.get();
        }

        if (auto* name = dynamic_cast<VariableExpr*>(target)) {
            // A variable holding a function value shadows a declared function of that name
            RuntimeValue held;
            bool isVariable = false;
            if (RuntimeValue* found = currentEnv->find(name->name.lexeme)) {
                held = *found;
                isVariable = true;
            }
            lastValue = (isVariable && held.type == "function")
                ? executeCallback(held, args)
                : callFunction(name->name.lexeme, args);
            return;
        }

        if (auto* dot = dynamic_cast<BinaryExpr*>(target); dot && dot->op.type == TokenType::DOT) {
            auto* moduleName = dynamic_cast<VariableExpr*>(dot->left.get());
            auto* functionName = dynamic_cast<VariableExpr*>(dot->right.get());
            if (moduleName && functionName) {
                auto module = moduleFunctions.find(moduleName->name.lexeme);
                if (module != moduleFunctions.end()) {
                    auto declared = module->second.find(functionName->name.lexeme);
                    if (declared != module->second.end() && declared->second.get().body) {
                        lastValue = callModuleFunction(module->first, declared->first, args, &declared->second.get());
                        return;
                    }
                    if (NativeRegistry::getInstance().isNative(module->first, functionName->name.lexeme)) {
                        lastValue = evaluateNativeCall(module->first, functionName->name.lexeme, args);
                        return;
                    }
                    error("Undefined function: " + module->first + "." + functionName->name.lexeme);
                }
            }
        }

        // Anything else must evaluate to a function value, e.g. `x |> makeAdder(2)` is
        // not that (it is makeAdder(x, 2)); `x |> (fn(v: int) int => v + 1)` is.
        target->accept(*this);
        if (lastValue.type != "function") {
            error("Right side of '|>' must be a function or a call, got " + lastValue.type);
        }
        lastValue = executeCallback(lastValue, args);
        return;
    }

    // Regular binary operators - evaluate both sides
   // std::cerr << "[DEBUG] BinaryExpr: operator type=" << static_cast<int>(expr.op.type) << std::endl;
   // std::cerr << "[DEBUG] Evaluating left side..." << std::endl;
    expr.left->accept(*this);
    RuntimeValue left = lastValue;
 //   std::cerr << "[DEBUG] Left side evaluated, type=" << left.type << std::endl;

  //  std::cerr << "[DEBUG] Evaluating right side..." << std::endl;
    expr.right->accept(*this);

    // (the operands are handed over, not copied: applyBinaryOperator sets lastValue anew)
    RuntimeValue right = std::move(lastValue);
    applyBinaryOperator(expr.op.type, std::move(left), std::move(right));
}

// Stores `value` in an assignable expression: a variable, a field (a.b) or an element (a[i]).
void Interpreter::assignTo(Expr* target, const RuntimeValue& value) {
    if (auto* varExpr = dynamic_cast<VariableExpr*>(target)) {
        currentEnv->assign(varExpr->name.lexeme, value);
        return;
    }
    if (auto* dotExpr = dynamic_cast<BinaryExpr*>(target)) {
        auto* field = dynamic_cast<VariableExpr*>(dotExpr->right.get());
        if (dotExpr->op.type == TokenType::DOT && field) {
            dotExpr->left->accept(*this);
            RuntimeValue owner = lastValue;
            seeThroughOptional(owner, field->name.lexeme);
            if (owner.type != "object") {
                error("Cannot assign to field '" + field->name.lexeme + "' of a value of type " + owner.type);
            }
            owner.asObject()->fields[field->name.lexeme] = value;
            return;
        }
    }
    if (auto* indexExpr = dynamic_cast<IndexExpr*>(target)) {
        indexExpr->object->accept(*this);
        RuntimeValue container = lastValue;
        indexExpr->index->accept(*this);
        RuntimeValue index = lastValue;
        storeElement(container, index, value);
        if (container.type != "object") assignTo(indexExpr->object.get(), container);
        return;
    }
    error("Invalid assignment target");
}

// Sets container[index] = value in place. `container` is a copy of the array or map
// (they have value semantics); the caller writes it back.
void Interpreter::storeElement(RuntimeValue& container, const RuntimeValue& index, const RuntimeValue& value) {
    auto* anyPtr = std::get_if<std::any>(&container.value);
    if (anyPtr && container.type.starts_with("array")) {
        if (index.type != "int") error("Array index must be an int, got " + index.type);
        int idx = index.asInt();
        auto checkBounds = [&](size_t size) {
            if (idx < 0 || idx >= static_cast<int>(size)) {
                error("Array index out of bounds: " + std::to_string(idx));
            }
        };
        auto mismatch = [&](const std::string& element) {
            error("Cannot store a value of type " + value.type + " in an array of " + element);
        };
        if (auto* ints = std::any_cast<std::vector<int>>(anyPtr)) {
            checkBounds(ints->size());
            if (value.type != "int") mismatch("int");
            (*ints)[idx] = value.asInt();
            return;
        }
        if (auto* doubles = std::any_cast<std::vector<double>>(anyPtr)) {
            checkBounds(doubles->size());
            if (value.type == "int") (*doubles)[idx] = value.asInt();
            else if (value.type == "double") (*doubles)[idx] = value.asDouble();
            else mismatch("double");
            return;
        }
        if (auto* strings = std::any_cast<std::vector<std::string>>(anyPtr)) {
            checkBounds(strings->size());
            if (value.type != "string") mismatch("string");
            (*strings)[idx] = value.asString();
            return;
        }
        if (auto* bools = std::any_cast<std::vector<bool>>(anyPtr)) {
            checkBounds(bools->size());
            if (value.type != "bool") mismatch("bool");
            (*bools)[idx] = value.asBool();
            return;
        }
        if (auto* values = std::any_cast<std::vector<RuntimeValue>>(anyPtr)) {
            checkBounds(values->size());
            (*values)[idx] = value;
            return;
        }
    }
    if (anyPtr && container.type.starts_with("map")) {
        if (index.type != "string" && index.type != "int") error("Map key must be a string or an int, got " + index.type);
        // Keys are strings; an int key names the entry written with that number ({1: "one"})
        std::string key = index.type == "int" ? std::to_string(index.asInt()) : index.asString();
        if (auto* stringMap = std::any_cast<std::unordered_map<std::string, std::string>>(anyPtr)) {
            if (value.type != "string") error("Cannot store a value of type " + value.type + " in a map of string");
            (*stringMap)[key] = value.asString();
            return;
        }
        if (auto* intMap = std::any_cast<std::unordered_map<std::string, int>>(anyPtr)) {
            if (value.type != "int") error("Cannot store a value of type " + value.type + " in a map of int");
            (*intMap)[key] = value.asInt();
            return;
        }
        if (auto* anyMap = std::any_cast<std::unordered_map<std::string, std::any>>(anyPtr)) {
            (*anyMap)[key] = runtimeValueToAny(value);
            return;
        }
    }
    error("Cannot assign to an element of type: " + container.type);
}

// Evaluates `left op right` for the arithmetic, comparison, bitwise and range operators.
// Sets and returns lastValue.
// Integers that do not fit an int (i64 values such as 5000000000) are held as a
// long long under the type "i64"; any that fit are plain ints.
// Above the largest i64 (u64 values up to 18446744073709551615) an integer is an
// unsigned long long under the type "u64".
static bool isUnsignedWide(const RuntimeValue& v) {
    if (v.type != "u64") return false;
    auto* anyPtr = std::get_if<std::any>(&v.value);
    return anyPtr && anyPtr->type() == typeid(unsigned long long);
}

static bool isWideInt(const RuntimeValue& v) {
    if (v.type == "u64") return isUnsignedWide(v);
    if (v.type != "i64") return false;
    auto* anyPtr = std::get_if<std::any>(&v.value);
    return anyPtr && anyPtr->type() == typeid(long long);
}

// As a signed 64-bit number (a value above the i64 range wraps: see exactIntOf)
static long long wideIntOf(const RuntimeValue& v) {
    if (auto* i = std::get_if<int>(&v.value)) return *i;
    if (isUnsignedWide(v)) return static_cast<long long>(std::any_cast<unsigned long long>(std::get<std::any>(v.value)));
    return std::any_cast<long long>(std::get<std::any>(v.value));
}

static RuntimeValue makeInteger(long long v) {
    if (v >= std::numeric_limits<int>::min() && v <= std::numeric_limits<int>::max()) {
        return RuntimeValue(static_cast<int>(v));
    }
    RuntimeValue wide;
    wide.value = std::any(v);
    wide.type = "i64";
    return wide;
}

// Integers are worked out exactly in 128 bits and kept in the smallest form that
// holds them: int, i64, or u64 for what lies above the i64 range.
using Int128 = __int128;
static const Int128 kMinI64 = std::numeric_limits<long long>::min();
static const Int128 kMaxI64 = std::numeric_limits<long long>::max();
static const Int128 kMaxU64 = static_cast<Int128>(std::numeric_limits<unsigned long long>::max());

static Int128 exactIntOf(const RuntimeValue& v) {
    if (auto* i = std::get_if<int>(&v.value)) return *i;
    if (isUnsignedWide(v)) return static_cast<Int128>(std::any_cast<unsigned long long>(std::get<std::any>(v.value)));
    return std::any_cast<long long>(std::get<std::any>(v.value));
}

static std::string exactToString(Int128 v) {
    if (v >= kMinI64 && v <= kMaxI64) return std::to_string(static_cast<long long>(v));
    if (v > 0 && v <= kMaxU64) return std::to_string(static_cast<unsigned long long>(v));
    bool negative = v < 0;
    unsigned __int128 magnitude = negative ? -static_cast<unsigned __int128>(v) : static_cast<unsigned __int128>(v);
    std::string digits;
    while (magnitude > 0) {
        digits.insert(digits.begin(), static_cast<char>('0' + static_cast<int>(magnitude % 10)));
        magnitude /= 10;
    }
    return (negative ? "-" : "") + digits;
}

// A result that fits neither i64 nor u64 wraps to 64 bits: as an unsigned number when
// an operand was above the i64 range, as a signed one otherwise.
static RuntimeValue makeExactInteger(Int128 v, bool unsignedWrap = false) {
    if (v >= kMinI64 && v <= kMaxI64) return makeInteger(static_cast<long long>(v));
    unsigned long long low = static_cast<unsigned long long>(v);
    if (v > kMaxU64 || v < kMinI64) {
        if (!unsignedWrap) return makeInteger(static_cast<long long>(low));
        if (low <= static_cast<unsigned long long>(std::numeric_limits<long long>::max())) {
            return makeInteger(static_cast<long long>(low));
        }
    }
    RuntimeValue wide;
    wide.value = std::any(low);
    wide.type = "u64";
    return wide;
}

RuntimeValue Interpreter::applyBinaryOperator(TokenType op, RuntimeValue left, RuntimeValue right) {
    // 64-bit integer arithmetic, when either operand is too large for an int
    if (isWideInt(left) || isWideInt(right)) {
        bool leftInt = isWideInt(left) || std::holds_alternative<int>(left.value);
        bool rightInt = isWideInt(right) || std::holds_alternative<int>(right.value);
        if (leftInt && rightInt) {
            Int128 a = exactIntOf(left), b = exactIntOf(right);
            bool wrapUnsigned = isUnsignedWide(left) || isUnsignedWide(right);
            switch (op) {
                case TokenType::PLUS: lastValue = makeExactInteger(a + b, wrapUnsigned); return lastValue;
                case TokenType::MINUS: lastValue = makeExactInteger(a - b, wrapUnsigned); return lastValue;
                case TokenType::STAR: {
                    Int128 product = 0;
                    if (__builtin_mul_overflow(a, b, &product)) {
                        // Beyond 128 bits: only the low 64 bits are kept anyway
                        product = static_cast<Int128>(static_cast<unsigned long long>(a) * static_cast<unsigned long long>(b));
                        if (!wrapUnsigned) product = static_cast<long long>(static_cast<unsigned long long>(product));
                    }
                    lastValue = makeExactInteger(product, wrapUnsigned);
                    return lastValue;
                }
                case TokenType::SLASH:
                    if (b == 0) error("Division by zero");
                    lastValue = makeExactInteger(a / b, wrapUnsigned); return lastValue;
                case TokenType::PERCENT:
                    if (b == 0) error("Division by zero (modulo)");
                    lastValue = makeExactInteger(a % b, wrapUnsigned); return lastValue;
                case TokenType::LESS: lastValue = RuntimeValue(a < b); return lastValue;
                case TokenType::LESS_EQUAL: lastValue = RuntimeValue(a <= b); return lastValue;
                case TokenType::GREATER: lastValue = RuntimeValue(a > b); return lastValue;
                case TokenType::GREATER_EQUAL: lastValue = RuntimeValue(a >= b); return lastValue;
                case TokenType::EQUAL_EQUAL: lastValue = RuntimeValue(a == b); return lastValue;
                case TokenType::BANG_EQUAL: lastValue = RuntimeValue(a != b); return lastValue;
                default: break;
            }
        } else {
            // With a double: as doubles
            if (isWideInt(left) && right.type == "double") left = RuntimeValue(static_cast<double>(exactIntOf(left)));
            if (isWideInt(right) && left.type == "double") right = RuntimeValue(static_cast<double>(exactIntOf(right)));
        }
    }

    // Mixed int/double operands: promote the int so `5 + 2.5`, `n < 2.5` etc. work
    if (left.type == "int" && right.type == "double" && std::holds_alternative<int>(left.value)) {
        left = RuntimeValue(static_cast<double>(std::get<int>(left.value)));
    } else if (left.type == "double" && right.type == "int" && std::holds_alternative<int>(right.value)) {
        right = RuntimeValue(static_cast<double>(std::get<int>(right.value)));
    }

    switch (op) {
        case TokenType::PLUS:
            if (left.type == "double" && right.type == "double") {
                lastValue = RuntimeValue(std::any(left.asDouble() + right.asDouble()), "double");
            } else if (left.type == "int" && right.type == "int") {
                lastValue = RuntimeValue(std::any(left.asInt() + right.asInt()), "int");
            } else if (left.type == "string" || right.type == "string" ||
                       (left.type == "char" && right.type == "char")) {
                // String concatenation: the other operand takes its println form
                lastValue = RuntimeValue(stringify(left) + stringify(right));
            } else if (left.type.starts_with("array") && right.type.starts_with("array")) {
                // [1, 2] + [3] is a new array holding the elements of both
                std::vector<RuntimeValue> joined, tail;
                if (!arrayElements(left, joined) || !arrayElements(right, tail)) {
                    error("Operator '+' cannot be applied to " + left.type + " and " + right.type);
                }
                joined.insert(joined.end(), tail.begin(), tail.end());
                lastValue = makeArray(joined, left.type == right.type ? left.type : "");
            } else {
                error("Operator '+' cannot be applied to " + left.type + " and " + right.type);
            }
            break;

        case TokenType::MINUS:
            if (left.type == "double" && right.type == "double") {
                lastValue = RuntimeValue(std::any(left.asDouble() - right.asDouble()), "double");
            } else {
                lastValue = RuntimeValue(std::any(left.asInt() - right.asInt()), "int");
            }
            break;

        case TokenType::STAR:
            if (left.type == "double" && right.type == "double") {
                lastValue = RuntimeValue(std::any(left.asDouble() * right.asDouble()), "double");
            } else {
                lastValue = RuntimeValue(std::any(left.asInt() * right.asInt()), "int");
            }
            break;

        case TokenType::SLASH:
            if (left.type == "double" && right.type == "double") {
                lastValue = RuntimeValue(std::any(left.asDouble() / right.asDouble()), "double");
            } else {
                int divisor = right.asInt();
                if (divisor == 0) error("Division by zero");
                // 64-bit arithmetic: INT_MIN / -1 must wrap, not trap
                lastValue = RuntimeValue(static_cast<int>(static_cast<long long>(left.asInt()) / divisor));
            }
            break;

        case TokenType::PERCENT:
            // Modulo operator - only works with integers
            if (left.type == "int" && right.type == "int") {
                int divisor = right.asInt();
                if (divisor == 0) error("Division by zero (modulo)");
                lastValue = RuntimeValue(static_cast<int>(static_cast<long long>(left.asInt()) % divisor));
            } else if ((left.type == "int" || left.type == "double") && (right.type == "int" || right.type == "double")) {
                // With a double on either side: the remainder as a double, signed like the left side
                double divisor = right.type == "int" ? right.asInt() : right.asDouble();
                if (divisor == 0.0) error("Division by zero (modulo)");
                double dividend = left.type == "int" ? left.asInt() : left.asDouble();
                lastValue = RuntimeValue(std::fmod(dividend, divisor));
            } else {
                throw std::runtime_error("Modulo operator requires numeric operands");
            }
            break;

        case TokenType::EQUAL_EQUAL:
            lastValue = RuntimeValue(valuesEqual(left, right));
            break;

        case TokenType::BANG_EQUAL:
            lastValue = RuntimeValue(!valuesEqual(left, right));
            break;

        case TokenType::LESS:
        case TokenType::LESS_EQUAL:
        case TokenType::GREATER:
        case TokenType::GREATER_EQUAL: {
            // Numbers by value, strings and chars lexicographically (byte order)
            int order = 0;
            if (left.type == "double" && right.type == "double") {
                double l = left.asDouble(), r = right.asDouble();
                if (l != l || r != r) { lastValue = RuntimeValue(false); break; } // NaN
                order = l < r ? -1 : (l > r ? 1 : 0);
            } else if (left.type == "int" && right.type == "int") {
                int l = left.asInt(), r = right.asInt();
                order = l < r ? -1 : (l > r ? 1 : 0);
            } else if (left.type == "string" && right.type == "string") {
                int c = left.asString().compare(right.asString());
                order = c < 0 ? -1 : (c > 0 ? 1 : 0);
            } else if (left.type == "char" && right.type == "char") {
                unsigned char l = static_cast<unsigned char>(left.asChar());
                unsigned char r = static_cast<unsigned char>(right.asChar());
                order = l < r ? -1 : (l > r ? 1 : 0);
            } else if ((left.type == "char" && right.type == "string") ||
                       (left.type == "string" && right.type == "char")) {
                // A character against text (`s[i] >= "0"`): compared as text
                std::string l = left.type == "char" ? std::string(1, left.asChar()) : left.asString();
                std::string r = right.type == "char" ? std::string(1, right.asChar()) : right.asString();
                int c = l.compare(r);
                order = c < 0 ? -1 : (c > 0 ? 1 : 0);
            } else {
                const char* symbol = op == TokenType::LESS ? "<" : op == TokenType::LESS_EQUAL ? "<="
                                   : op == TokenType::GREATER ? ">" : ">=";
                error(std::string("Type error in ") + symbol + " comparison: cannot compare " +
                      left.type + " with " + right.type);
            }
            bool result = op == TokenType::LESS ? order < 0 : op == TokenType::LESS_EQUAL ? order <= 0
                        : op == TokenType::GREATER ? order > 0 : order >= 0;
            lastValue = RuntimeValue(result);
            break;
        }

        case TokenType::BITWISE_AND:
            if (left.type == "int" && right.type == "int") {
                lastValue = RuntimeValue(std::any(left.asInt() & right.asInt()), "int");
            } else {
                error("Bitwise AND requires integer operands");
            }
            break;

        case TokenType::BITWISE_OR:
            if (left.type == "int" && right.type == "int") {
                lastValue = RuntimeValue(std::any(left.asInt() | right.asInt()), "int");
            } else {
                error("Bitwise OR requires integer operands");
            }
            break;

        case TokenType::BITWISE_XOR:
            if (left.type == "int" && right.type == "int") {
                lastValue = RuntimeValue(std::any(left.asInt() ^ right.asInt()), "int");
            } else {
                error("Bitwise XOR requires integer operands");
            }
            break;

        case TokenType::LEFT_SHIFT:
            if (left.type == "int" && right.type == "int") {
                lastValue = RuntimeValue(std::any(left.asInt() << right.asInt()), "int");
            } else {
                error("Left shift requires integer operands");
            }
            break;

        case TokenType::RIGHT_SHIFT:
            if (left.type == "int" && right.type == "int") {
                lastValue = RuntimeValue(std::any(left.asInt() >> right.asInt()), "int");
            } else {
                error("Right shift requires integer operands");
            }
            break;

        case TokenType::DOT_DOT:
        case TokenType::DOT_DOT_EQUAL:
            if (left.type == "int" && right.type == "int") {
                int start = left.asInt();
                // a..b is [a, b); a..=b is [a, b]
                long long end = static_cast<long long>(right.asInt()) + (op == TokenType::DOT_DOT_EQUAL ? 1 : 0);
                std::vector<int> range;
                if (start < end) {
                    // Reserve to avoid reallocations
                    range.reserve(static_cast<size_t>(end - start));
                    for (long long i = start; i < end; ++i) {
                        range.push_back(static_cast<int>(i));
                    }
                }
                lastValue = RuntimeValue(std::any(range), "array<int>");
            } else {
                error("Range operator requires integer operands");
            }
            break;

        default:
            error("Unsupported binary operator");
    }
    return lastValue;
}

void Interpreter::visit(UnaryExpr& expr) {
    // A negative integer literal is read as one number, so that -2147483648 (whose
    // digits alone do not fit an int) is the smallest int
    if (expr.op.type == TokenType::MINUS) {
        auto* literal = dynamic_cast<LiteralExpr*>(expr.right.get());
        if (literal && literal->type == TokenType::NUMBER && !literal->value.empty() &&
            literal->value.size() <= 19 &&
            std::all_of(literal->value.begin(), literal->value.end(),
                        [](unsigned char c) { return std::isdigit(c) != 0; })) {
            try {
                lastValue = makeInteger(std::stoll("-" + literal->value));
            } catch (const std::out_of_range&) {
                error("Number literal out of range: -" + literal->value +
                      " (integers are 64-bit: -9223372036854775808 to 18446744073709551615)");
            }
            return;
        }
    }

    expr.right->accept(*this);
    RuntimeValue operand = lastValue;

    switch (expr.op.type) {
        case TokenType::MINUS:
            if (operand.type == "double") {
                lastValue = RuntimeValue(std::any(-operand.asDouble()), "double");
            } else if (isWideInt(operand)) {
                lastValue = makeExactInteger(-exactIntOf(operand));
            } else {
                lastValue = RuntimeValue(std::any(-operand.asInt()), "int");
            }
            break;

        case TokenType::NOT:
        case TokenType::BANG:
            lastValue = RuntimeValue(!isTruthy(operand));
            break;

        case TokenType::BITWISE_NOT:
            if (operand.type == "int") {
                lastValue = RuntimeValue(std::any(~operand.asInt()), "int");
            } else {
                error("Bitwise NOT requires integer operand");
            }
            break;

        default:
            error("Unsupported unary operator");
    }
}

void Interpreter::visit(LiteralExpr& expr) {
    switch (expr.type) {
        case TokenType::NUMBER:
            // Read from the text once; afterwards the number is at hand
            if (expr.numberKind == 1) {
                lastValue = RuntimeValue(std::any(expr.intNumber), "int");
                break;
            }
            if (expr.numberKind == 2) {
                lastValue = RuntimeValue(std::any(expr.doubleNumber), "double");
                break;
            }
            try {
                if (isFloatLiteral(expr.value)) {
                    expr.doubleNumber = parseFloatLiteral(expr.value);
                    expr.numberKind = 2;
                    lastValue = RuntimeValue(std::any(expr.doubleNumber), "double");
                } else if (expr.value.size() >= 10 && expr.value.size() <= 20 &&
                           std::all_of(expr.value.begin(), expr.value.end(),
                                       [](unsigned char c) { return std::isdigit(c) != 0; })) {
                    // May be too large for an int: a 64-bit integer then, and above the
                    // i64 range an unsigned one (stoull throws past 18446744073709551615)
                    lastValue = makeExactInteger(static_cast<Int128>(std::stoull(expr.value)));
                } else {
                    expr.intNumber = parseIntLiteral(expr.value);
                    expr.numberKind = 1;
                    lastValue = RuntimeValue(std::any(expr.intNumber), "int");
                }
            } catch (const std::out_of_range&) {
                error("Number literal out of range: " + expr.value +
                      " (integers are 64-bit: -9223372036854775808 to 18446744073709551615)");
            } catch (const std::invalid_argument&) {
                error("Invalid number literal: " + expr.value);
            }
            break;

        case TokenType::STRING:
            lastValue = RuntimeValue(std::any(expr.value), "string");
            break;

        case TokenType::CHAR:
            // Store char as a single character (first character of the string)
            if (!expr.value.empty()) {
                lastValue = RuntimeValue(std::any(expr.value[0]), "char");
            }
            break;

        case TokenType::TRUE:
            lastValue = RuntimeValue(true);
            break;

        case TokenType::FALSE:
            lastValue = RuntimeValue(false);
            break;

        case TokenType::NONE:
            lastValue = RuntimeValue(std::any(), "void");
            break;

        default:
            error("Unsupported literal type");
    }
}

void Interpreter::visit(VariableExpr& expr) {
    if (RuntimeValue* held = currentEnv->find(expr.name.lexeme)) {
        lastValue = *held;
        // Inside `if x != None { ... }` x is the value it holds, not the Optional around it
        if (expr.narrowed) unwrapPresent(lastValue);
        return;
    }
    // A declared function used as a value: `apply(twice, 4)`, `val t = twice;`
    const std::string& name = expr.name.lexeme;
    bool inModule = !currentExecutingModule.empty() && moduleFunctions.count(currentExecutingModule) &&
                    moduleFunctions.at(currentExecutingModule).count(name);
    if (inModule || functions.count(name)) {
        auto closure = std::make_shared<Closure>();
        closure->body = nullptr;
        closure->functionName = name;
        if (inModule) closure->moduleName = currentExecutingModule;
        lastValue = RuntimeValue(std::any(closure), "function");
        return;
    }
    throw std::runtime_error("Undefined variable: " + name);
}

// Evaluates the arguments of a call. `...xs` spreads an array into separate arguments;
// `name: value` arguments are set aside for bindParameters.
std::vector<RuntimeValue> Interpreter::evaluateArguments(CallExpr& expr) {
    std::vector<RuntimeValue> args;
    std::vector<std::pair<std::string, RuntimeValue>> named;
    for (size_t i = 0; i < expr.arguments.size(); ++i) {
        Expr* argument = expr.arguments[i].get();
        if (auto* spread = dynamic_cast<UnaryExpr*>(argument); spread && spread->op.type == TokenType::DOT_DOT_DOT) {
            spread->right->accept(*this);
            std::vector<RuntimeValue> elements;
            if (!arrayElements(lastValue, elements)) {
                error("'...' needs an array to spread, got " + lastValue.type);
            }
            args.insert(args.end(), elements.begin(), elements.end());
            continue;
        }
        argument->accept(*this);
        if (i < expr.argNames.size() && !expr.argNames[i].empty()) {
            named.emplace_back(expr.argNames[i], lastValue);
        } else {
            if (!named.empty()) error("A positional argument cannot follow a named argument");
            args.push_back(lastValue);
        }
    }
    pendingNamedArgs = std::move(named);
    return args;
}

void Interpreter::visit(CallExpr& expr) {
    // For the trace of an uncaught error: the line that names what is called
    {
        Expr* named = expr.callee.get();
        if (auto* member = dynamic_cast<BinaryExpr*>(named)) named = member->right.get();
        auto* name = dynamic_cast<VariableExpr*>(named);
        int line = name && name->name.line > 0 ? name->name.line : expr.paren.line;
        if (line > 0) currentLine = line;
    }
    // Named arguments not taken by the callee (a native, a closure) are an error
    struct NamedArgsGuard {
        Interpreter& interp;
        ~NamedArgsGuard() { interp.pendingNamedArgs.clear(); }
    } namedArgsGuard{*this};

    // Built-in constructors Some(v), Ok(v), Err(e), unless the program defines its own
    if (auto* ctor = dynamic_cast<VariableExpr*>(expr.callee.get())) {
        const std::string& n = ctor->name.lexeme;
        if ((n == "Some" || n == "Ok" || n == "Err") && !functions.count(n) && !classes.count(n)) {
            if (expr.arguments.size() > 1 || (n != "Ok" && expr.arguments.empty())) {
                error(n + "() takes exactly one argument");
            }
            RuntimeValue payload;
            if (!expr.arguments.empty()) {
                expr.arguments[0]->accept(*this);
                payload = lastValue;
            }
            lastValue = n == "Some" ? makeOptional(true, payload) : makeResult(n == "Ok", payload);
            return;
        }
    }

    // super(args) runs the parent constructor on this instance; super.m(args) calls the
    // parent's version of a method. The parent is that of the class whose code is running.
    {
        auto* superCtor = dynamic_cast<VariableExpr*>(expr.callee.get());
        auto* superDot = dynamic_cast<BinaryExpr*>(expr.callee.get());
        VariableExpr* superRef = nullptr;
        std::string member = "constructor";
        if (superCtor && superCtor->name.type == TokenType::SUPER) {
            superRef = superCtor;
        } else if (superDot && superDot->op.type == TokenType::DOT) {
            auto* left = dynamic_cast<VariableExpr*>(superDot->left.get());
            auto* right = dynamic_cast<VariableExpr*>(superDot->right.get());
            if (left && right && left->name.type == TokenType::SUPER) {
                superRef = left;
                member = right->name.lexeme;
            }
        }
        if (superRef) {
            RuntimeValue* self = currentEnv->find("this");
            RuntimeValue* owner = currentEnv->find("__class");
            if (!self || !owner || self->type != "object") error("'super' can only be used inside a method of a class");
            auto cls = classes.find(owner->asString());
            if (cls == classes.end() || cls->second.parentNames.empty()) {
                error("'super' used in class " + owner->asString() + ", which has no superclass");
            }
            std::shared_ptr<ClassInstance> instance = self->asObject();
            std::string parent = cls->second.superclassName;
            std::vector<RuntimeValue> args = evaluateArguments(expr);
            std::string definedIn;
            FunctionDecl* target = nullptr;
            for (const auto& candidate : cls->second.parentNames) {
                target = findMethod(candidate, member, &definedIn);
                if (target) break;
            }
            if (!target) {
                if (member == "constructor" && parent == "Error" && !classes.count("Error")) {
                    // The built-in Error: super(message)
                    if (args.size() > 1) error("Error takes one argument, its message");
                    instance->fields["message"] = RuntimeValue(args.empty() ? std::string("") : stringify(args[0]));
                    lastValue = RuntimeValue();
                    return;
                }
                if (member == "constructor") {
                    if (!args.empty()) error("Class " + parent + " has no constructor that takes arguments");
                    lastValue = RuntimeValue();
                    return;
                }
                error("Undefined method: " + parent + "::" + member + " (called through super)");
            }
            lastValue = callMethod(instance, target, definedIn, args);
            return;
        }
    }

    // Built-in constructors written as calls
    if (auto* intrinsic = dynamic_cast<VariableExpr*>(expr.callee.get())) {
        const std::string& iname = intrinsic->name.lexeme;
        // Built-in Error("message") when no user/module class named Error is loaded
        if (iname == "Error" && !classes.count("Error") && !functions.count("Error")) {
            RuntimeValue message(std::string(""));
            if (!expr.arguments.empty()) {
                expr.arguments[0]->accept(*this);
                message = lastValue;
            }
            auto errorObj = std::make_shared<ClassInstance>();
            errorObj->className = "Error";
            errorObj->fields["message"] = message;
            lastValue = RuntimeValue(errorObj);
            return;
        }
    }

    // Enum variant constructor: Color.Custom(1, 2, 3)
    if (auto* binExpr = dynamic_cast<BinaryExpr*>(expr.callee.get())) {
        if (binExpr->op.type == TokenType::DOT && !enumVariants.empty()) {
            auto* leftVar = dynamic_cast<VariableExpr*>(binExpr->left.get());
            auto* rightVar = dynamic_cast<VariableExpr*>(binExpr->right.get());
            if (leftVar && rightVar) {
                auto it = enumVariants.find(leftVar->name.lexeme + "." + rightVar->name.lexeme);
                if (it != enumVariants.end()) {
                    const EnumVariant& variant = it->second;
                    if (expr.arguments.size() != variant.fieldNames.size()) {
                        error(it->first + " expects " + std::to_string(variant.fieldNames.size()) +
                              " argument(s), got " + std::to_string(expr.arguments.size()));
                    }
                    auto instance = std::make_shared<ClassInstance>();
                    instance->className = it->first;
                    for (size_t i = 0; i < expr.arguments.size(); ++i) {
                        expr.arguments[i]->accept(*this);
                        instance->fields[variant.fieldNames[i]] = lastValue;
                    }
                    lastValue = RuntimeValue(instance);
                    return;
                }
            }
        }
    }

    // Check if this is a dot call (module.function() or object.method())
    if (auto* binExpr = dynamic_cast<BinaryExpr*>(expr.callee.get())) {
        if (binExpr->op.type == TokenType::DOT) {
            // Evaluate the left side
            RuntimeValue leftValue;
            bool isStaticType = false;
            if (auto* staticVar = dynamic_cast<VariableExpr*>(binExpr->left.get())) {
                // Result.ok(...) / Result.err(...) / Optional.some(...) / Optional.none():
                // `Result` and `Optional` are type names, not variables (handled further down)
                const std::string& n = staticVar->name.lexeme;
                if (n == "Result" || n == "Optional") isStaticType = currentEnv->find(n) == nullptr;
            }
            if (!isStaticType) {
                auto* receiver = dynamic_cast<VariableExpr*>(binExpr->left.get());
                auto* called = dynamic_cast<VariableExpr*>(binExpr->right.get());
                if (receiver && called && callOnArrayInPlace(*receiver, called->name.lexeme, expr)) return;
                binExpr->left->accept(*this);
                leftValue = lastValue;
            }

            if (auto* rightVar = dynamic_cast<VariableExpr*>(binExpr->right.get())) {
                std::string methodName = rightVar->name.lexeme;
                seeThroughOptional(leftValue, methodName);

                // Evaluate arguments
                std::vector<RuntimeValue> args = evaluateArguments(expr);

                // A character answers the string methods
                if (leftValue.type == "char") leftValue = RuntimeValue(std::string(1, leftValue.asChar()));

                // Handle string method calls (content.split(), content.length(), etc.)
                if (leftValue.type == "string") {
                    // Map string methods to strings module functions
                    // The string itself becomes the first argument
                    args.insert(args.begin(), leftValue);
                    lastValue = evaluateNativeCall("strings", methodName, args);
                    return;
                }

                // Handle array method calls (array.length(), array.first(), etc.)
                if (leftValue.type.starts_with("array")) {
                    if (auto* anyPtr = std::get_if<std::any>(&leftValue.value)) {
                        // Arrays are values: a mutating method works on leftValue, so the result
                        // has to be written back to the variable, field or element it was read from.
                        auto storeBack = [&]() { storeReceiver(binExpr->left.get(), leftValue); };

                        // Typed fast paths for int, double and string arrays (no element copies)
                        auto typedArrayMethod = [&](auto* vec) -> bool {
                            using Elem = typename std::remove_reference_t<decltype(*vec)>::value_type;
                            auto fromValue = [&](const RuntimeValue& v) -> Elem {
                                if constexpr (std::is_same_v<Elem, int>) {
                                    return v.asInt();
                                } else if constexpr (std::is_same_v<Elem, double>) {
                                    if (std::holds_alternative<int>(v.value)) return static_cast<double>(std::get<int>(v.value));
                                    return v.asDouble();
                                } else {
                                    return v.asString();
                                }
                            };
                            if (methodName == "filter") {
                                if (args.empty()) error("filter requires a callback");
                                std::remove_reference_t<decltype(*vec)> kept;
                                for (const auto& item : *vec) {
                                    std::vector<RuntimeValue> cbArgs = {RuntimeValue(item)};
                                    RuntimeValue keep = executeCallback(args[0], cbArgs);
                                    if (!std::holds_alternative<bool>(keep.value)) {
                                        error("filter callback must return a bool, got " + keep.type);
                                    }
                                    if (keep.asBool()) kept.push_back(item);
                                }
                                lastValue = RuntimeValue(std::any(kept), leftValue.type);
                                return true;
                            }
                            if (methodName == "reduce") {
                                // reduce(callback, initial): callback receives (accumulator, item)
                                if (args.size() < 2) error("reduce requires a callback and an initial value");
                                RuntimeValue acc = args[1];
                                for (const auto& item : *vec) {
                                    std::vector<RuntimeValue> cbArgs = {acc, RuntimeValue(item)};
                                    acc = executeCallback(args[0], cbArgs);
                                }
                                lastValue = acc;
                                return true;
                            }
                            if (methodName == "pop") {
                                if (vec->empty()) error("pop() called on an empty array");
                                Elem last = vec->back();
                                vec->pop_back();
                                storeBack();
                                lastValue = RuntimeValue(last);
                                return true;
                            }
                            if (methodName == "push" || methodName == "add") {
                                if (args.empty()) error(methodName + "() requires a value argument");
                                vec->push_back(fromValue(args[0]));
                                storeBack();
                                lastValue = RuntimeValue(std::any(), "void");
                                return true;
                            }
                            if (methodName == "clear") {
                                vec->clear();
                                storeBack();
                                lastValue = RuntimeValue(std::any(), "void");
                                return true;
                            }
                            return false;
                        };
                        if (auto* ints = std::any_cast<std::vector<int>>(anyPtr)) {
                            if (typedArrayMethod(ints)) return;
                        } else if (auto* strs = std::any_cast<std::vector<std::string>>(anyPtr)) {
                            if (typedArrayMethod(strs)) return;
                        } else if (auto* dbls = std::any_cast<std::vector<double>>(anyPtr)) {
                            if (typedArrayMethod(dbls)) return;
                        }

                        // Everything else, for every element type
                        bool mutated = false;
                        if (callArrayMethod(leftValue, methodName, args, mutated)) {
                            if (mutated) {
                                RuntimeValue result = lastValue;
                                storeBack();
                                lastValue = result;
                            }
                            return;
                        }
                    }
                    error("Unknown array method: " + methodName);
                }

                // Handle map method calls (map.get(), map.set(), map.has(), etc.)
                if (leftValue.type.starts_with("map")) {
                    bool mapMutated = false;
                    if (callMapMethod(leftValue, methodName, args, mapMutated)) {
                        if (mapMutated) {
                            RuntimeValue result = lastValue;
                            storeReceiver(binExpr->left.get(), leftValue);
                            lastValue = result;
                        }
                        return;
                    }
                    if (methodName == "forEach") {
                         if (args.empty()) error("forEach requires a callback");
                         auto callback = args[0];
                         
                         if (auto* anyPtr = std::get_if<std::any>(&leftValue.value)) {
                             bool handled = false;
                             try {
                                 auto& map = std::any_cast<std::unordered_map<std::string, std::any>&>(*anyPtr);
                                 for (const auto& pair : map) {
                                     std::vector<RuntimeValue> cbArgs;
                                     cbArgs.push_back(RuntimeValue(pair.first));
                                     
                                     // Handle std::any wrapping
                                     if (pair.second.type() == typeid(int)) cbArgs.push_back(RuntimeValue(std::any_cast<int>(pair.second)));
                                     else if (pair.second.type() == typeid(double)) cbArgs.push_back(RuntimeValue(std::any_cast<double>(pair.second)));
                                     else if (pair.second.type() == typeid(std::string)) cbArgs.push_back(RuntimeValue(std::any_cast<std::string>(pair.second)));
                                     else if (pair.second.type() == typeid(bool)) cbArgs.push_back(RuntimeValue(std::any_cast<bool>(pair.second)));
                                     else cbArgs.push_back(RuntimeValue(pair.second, "any"));
                                     
                                     executeCallback(callback, cbArgs);
                                 }
                                 handled = true;
                             } catch (...) {}

                             if (!handled) {
                                 try {
                                     auto& map = std::any_cast<std::unordered_map<std::string, std::string>&>(*anyPtr);
                                     for (const auto& pair : map) {
                                         std::vector<RuntimeValue> cbArgs;
                                         cbArgs.push_back(RuntimeValue(pair.first));
                                         cbArgs.push_back(RuntimeValue(pair.second));
                                         executeCallback(callback, cbArgs);
                                     }
                                     handled = true;
                                 } catch (...) {}
                             }
                             
                             if (!handled) {
                                 try {
                                     auto& map = std::any_cast<std::unordered_map<std::string, int>&>(*anyPtr);
                                     for (const auto& pair : map) {
                                         std::vector<RuntimeValue> cbArgs;
                                         cbArgs.push_back(RuntimeValue(pair.first));
                                         cbArgs.push_back(RuntimeValue(pair.second));
                                         executeCallback(callback, cbArgs);
                                     }
                                     handled = true;
                                 } catch (...) {}
                             }
                             
                             if (handled) {
                                 lastValue = RuntimeValue(std::any(), "void");
                                 return;
                             }
                         }
                    } else if (methodName == "map") {
                        if (args.empty()) error("map requires a callback");
                         auto callback = args[0];
                         
                         if (auto* anyPtr = std::get_if<std::any>(&leftValue.value)) {
                             std::vector<RuntimeValue> results;
                             bool handled = false;
                             
                             try {
                                 auto& map = std::any_cast<std::unordered_map<std::string, std::any>&>(*anyPtr);
                                 for (const auto& pair : map) {
                                     std::vector<RuntimeValue> cbArgs;
                                     cbArgs.push_back(RuntimeValue(pair.first));
                                     // Handle std::any wrapping
                                     if (pair.second.type() == typeid(int)) cbArgs.push_back(RuntimeValue(std::any_cast<int>(pair.second)));
                                     else if (pair.second.type() == typeid(double)) cbArgs.push_back(RuntimeValue(std::any_cast<double>(pair.second)));
                                     else if (pair.second.type() == typeid(std::string)) cbArgs.push_back(RuntimeValue(std::any_cast<std::string>(pair.second)));
                                     else if (pair.second.type() == typeid(bool)) cbArgs.push_back(RuntimeValue(std::any_cast<bool>(pair.second)));
                                     else cbArgs.push_back(RuntimeValue(pair.second, "any"));
                                     
                                     results.push_back(executeCallback(callback, cbArgs));
                                 }
                                 handled = true;
                             } catch (...) {}

                             if (!handled) {
                                 try {
                                     auto& map = std::any_cast<std::unordered_map<std::string, std::string>&>(*anyPtr);
                                     for (const auto& pair : map) {
                                         std::vector<RuntimeValue> cbArgs;
                                         cbArgs.push_back(RuntimeValue(pair.first));
                                         cbArgs.push_back(RuntimeValue(pair.second));
                                         results.push_back(executeCallback(callback, cbArgs));
                                     }
                                     handled = true;
                                 } catch (...) {}
                             }
                             
                             if (!handled) {
                                 try {
                                     auto& map = std::any_cast<std::unordered_map<std::string, int>&>(*anyPtr);
                                     for (const auto& pair : map) {
                                         std::vector<RuntimeValue> cbArgs;
                                         cbArgs.push_back(RuntimeValue(pair.first));
                                         cbArgs.push_back(RuntimeValue(pair.second));
                                         results.push_back(executeCallback(callback, cbArgs));
                                     }
                                     handled = true;
                                 } catch (...) {}
                             }
                             
                             if (handled) {
                                 if (results.empty()) {
                                     lastValue = RuntimeValue(std::any(std::vector<int>()), "array<int>"); // Default empty
                                 } else if (results[0].type == "int") {
                                      std::vector<int> resVec;
                                      for (const auto& r : results) resVec.push_back(r.asInt());
                                      lastValue = RuntimeValue(std::any(resVec), "array<int>");
                                 } else if (results[0].type == "string") {
                                      std::vector<std::string> resVec;
                                      for (const auto& r : results) resVec.push_back(r.asString());
                                      lastValue = RuntimeValue(std::any(resVec), "array<string>");
                                 } else {
                                     // Default to array<any> if mixed or unsupported
                                     // But std::any stores vector<T>, not vector<any> usually for primitives.
                                     // Support generic array<any> not fully implemented perhaps?
                                      error("Unsupported map result type: " + results[0].type);
                                 }
                                 return;
                             }
                         }
                    }

                    // entries() implementation
                     else if (methodName == "entries") {
                         if (auto* anyPtr = std::get_if<std::any>(&leftValue.value)) {
                             // std::cerr << "Debug: Map check. Type: " << anyPtr->type().name() << std::endl;
                             std::vector<RuntimeValue> results;
                             bool handled = false;
                             
                             auto createPair = [&](RuntimeValue k, RuntimeValue v) -> RuntimeValue {
                                 auto instance = std::make_shared<ClassInstance>();
                                 instance->className = "Pair";
                                 // Simple field assignment, assuming Pair structure
                                 instance->fields["first"] = k;
                                 instance->fields["second"] = v;
                                 // Ideally register with GC, but ignoring for brevity in this patch
                                 // gc.registerObject(instance); 
                                 return RuntimeValue(std::any(instance), "object");
                             };

                             try {
                                 auto& map = std::any_cast<std::unordered_map<std::string, std::any>&>(*anyPtr);
                                 for (const auto& pair : map) {
                                      RuntimeValue key(pair.first);
                                      RuntimeValue val;
                                      // Unwrap commonly used types
                                      if (pair.second.type() == typeid(int)) val = RuntimeValue(std::any_cast<int>(pair.second));
                                      else if (pair.second.type() == typeid(double)) val = RuntimeValue(std::any_cast<double>(pair.second));
                                      else if (pair.second.type() == typeid(std::string)) val = RuntimeValue(std::any_cast<std::string>(pair.second));
                                      else if (pair.second.type() == typeid(bool)) val = RuntimeValue(std::any_cast<bool>(pair.second));
                                      else val = RuntimeValue(pair.second, "any");
                                      
                                      results.push_back(createPair(key, val));
                                 }
                                 handled = true;
                             } catch (...) {}

                             if (!handled) {
                                 try {
                                     auto& map = std::any_cast<std::unordered_map<std::string, std::string>&>(*anyPtr);
                                     for (const auto& pair : map) {
                                         results.push_back(createPair(RuntimeValue(pair.first), RuntimeValue(pair.second)));
                                     }
                                     handled = true;
                                 } catch (...) {}
                             }

                             if (handled) {
                                 lastValue = RuntimeValue(std::any(results), "array<any>");
                                 return;
                             }
                         }
                    }


                    // Map methods forward to the maps module with map as first argument
                    args.insert(args.begin(), leftValue);
                    lastValue = evaluateNativeCall("maps", methodName, args);
                    return;
                }

                // Handle List, Set, Queue, Stack method calls
                if (leftValue.type.starts_with("List<") || leftValue.type.starts_with("Set<") ||
                    leftValue.type.starts_with("Queue<") || leftValue.type.starts_with("Stack<")) {
                    if (auto* anyPtr = std::get_if<std::any>(&leftValue.value)) {
                        // All these collections are backed by std::vector<std::any>
                        try {
                            auto& vec = std::any_cast<std::vector<std::any>&>(*anyPtr);

                            if (methodName == "forEach") {
                                if (args.empty()) error("forEach requires a callback");
                                auto callback = args[0];
                                for (const auto& item : vec) {
                                    std::vector<RuntimeValue> cbArgs;
                                    // Convert std::any to RuntimeValue
                                    if (item.type() == typeid(int)) {
                                        cbArgs.push_back(RuntimeValue(std::any_cast<int>(item)));
                                    } else if (item.type() == typeid(double)) {
                                        cbArgs.push_back(RuntimeValue(std::any_cast<double>(item)));
                                    } else if (item.type() == typeid(std::string)) {
                                        cbArgs.push_back(RuntimeValue(std::any_cast<std::string>(item)));
                                    } else if (item.type() == typeid(bool)) {
                                        cbArgs.push_back(RuntimeValue(std::any_cast<bool>(item)));
                                    } else {
                                        cbArgs.push_back(RuntimeValue(item, "any"));
                                    }
                                    executeCallback(callback, cbArgs);
                                }
                                lastValue = RuntimeValue(std::any(), "void");
                                return;
                            } else if (methodName == "map") {
                                if (args.empty()) error("map requires a callback");
                                auto callback = args[0];

                                if (vec.empty()) {
                                    lastValue = RuntimeValue(std::any(std::vector<std::any>()), leftValue.type);
                                    return;
                                }

                                std::vector<RuntimeValue> results;
                                for (const auto& item : vec) {
                                    std::vector<RuntimeValue> cbArgs;
                                    if (item.type() == typeid(int)) {
                                        cbArgs.push_back(RuntimeValue(std::any_cast<int>(item)));
                                    } else if (item.type() == typeid(double)) {
                                        cbArgs.push_back(RuntimeValue(std::any_cast<double>(item)));
                                    } else if (item.type() == typeid(std::string)) {
                                        cbArgs.push_back(RuntimeValue(std::any_cast<std::string>(item)));
                                    } else if (item.type() == typeid(bool)) {
                                        cbArgs.push_back(RuntimeValue(std::any_cast<bool>(item)));
                                    } else {
                                        cbArgs.push_back(RuntimeValue(item, "any"));
                                    }
                                    results.push_back(executeCallback(callback, cbArgs));
                                }

                                // Convert results to appropriate type
                                if (results[0].type == "int") {
                                    std::vector<int> resVec;
                                    for (const auto& r : results) resVec.push_back(r.asInt());
                                    lastValue = RuntimeValue(std::any(resVec), "array<int>");
                                } else if (results[0].type == "string") {
                                    std::vector<std::string> resVec;
                                    for (const auto& r : results) resVec.push_back(r.asString());
                                    lastValue = RuntimeValue(std::any(resVec), "array<string>");
                                } else {
                                    error("Unsupported map result type: " + results[0].type);
                                }
                                return;
                            } else if (methodName == "length") {
                                lastValue = RuntimeValue(static_cast<int>(vec.size()));
                                return;
                            }
                        } catch (const std::bad_any_cast&) {
                            error("Internal error: Failed to cast collection value");
                        }
                    }
                    error("Unknown method '" + methodName + "' for collection type: " + leftValue.type);
                }

                // Handle object method calls
                if (leftValue.type == "object") {
                    auto instance = leftValue.asObject();

                    // Handle Result type methods (io::Result or Result)
                    if (instance->className == "io::Result" || instance->className == "Result") {
                        if (methodName == "ok" || methodName == "isOk") {
                            // Return the isOk flag
                            lastValue = instance->fields["isOk"];
                            return;
                        } else if (methodName == "isErr") {
                            lastValue = RuntimeValue(!instance->fields["isOk"].asBool());
                            return;
                        } else if (methodName == "unwrapOr" && args.size() == 1) {
                            lastValue = instance->fields["isOk"].asBool() ? instance->fields["value"] : args[0];
                            return;
                        } else if (methodName == "err") {
                            // Return the error object
                            lastValue = instance->fields["error"];
                            return;
                        } else if (methodName == "unwrap") {
                            // Return value if ok, otherwise throw error
                            bool isOk = instance->fields["isOk"].asBool();
                            if (isOk) {
                                lastValue = instance->fields["value"];
                            } else {
                                auto errorObj = instance->fields["error"].asObject();
                                std::string errMsg = errorObj->fields["message"].asString();
                                error("unwrap() called on Err result: " + errMsg);
                            }
                            return;
                        }
                    }

                    // Handle Optional type methods
                    if (instance->className == "Optional" || instance->className.find("Optional<") == 0) {
                        if (methodName == "isSome") {
                            lastValue = instance->fields["hasValue"];
                            return;
                        } else if (methodName == "isNone") {
                            bool hasValue = instance->fields["hasValue"].asBool();
                            lastValue = RuntimeValue(!hasValue);
                            return;
                        } else if (methodName == "unwrap") {
                            bool hasValue = instance->fields["hasValue"].asBool();
                            if (hasValue) {
                                lastValue = instance->fields["value"];
                            } else {
                                error("unwrap() called on None optional");
                            }
                            return;
                        } else if (methodName == "unwrapOr") {
                            bool hasValue = instance->fields["hasValue"].asBool();
                            if (hasValue) {
                                lastValue = instance->fields["value"];
                            } else if (!args.empty()) {
                                lastValue = args[0];
                            } else {
                                error("unwrapOr() requires a default value argument");
                            }
                            return;
                        }
                    }

                    if (callFutureMethod(RuntimeValue(instance), methodName, args)) return;
                    outArgument.reset();
                    if (callStdObjectMethod(instance, methodName, args)) {
                        // conn.read(buffer) fills its argument: arrays are values, so the
                        // filled array is stored where the argument came from
                        if (outArgument && !expr.arguments.empty()) {
                            RuntimeValue result = lastValue;
                            storeReceiver(expr.arguments[0].get(), *outArgument);
                            lastValue = result;
                        }
                        outArgument.reset();
                        return;
                    }

                    // Handle WaitGroup type methods
                    if (instance->className == "WaitGroup") {
                        if (methodName == "add") {
                            int delta = args.empty() ? 1 : args[0].asInt();
                            int current = instance->fields["count"].asInt();
                            instance->fields["count"] = RuntimeValue(current + delta);
                            lastValue = RuntimeValue();
                            return;
                        } else if (methodName == "done") {
                            int current = instance->fields["count"].asInt();
                            instance->fields["count"] = RuntimeValue(current - 1);
                            interpreterChanged.notify_all();
                            lastValue = RuntimeValue();
                            return;
                        } else if (methodName == "wait") {
                            waitUntil([&]() { return instance->fields["count"].asInt() <= 0; }, "WaitGroup.wait()");
                            lastValue = RuntimeValue();
                            return;
                        }
                    }

                    // Handle Mutex type methods
                    if (instance->className == "Mutex") {
                        if (methodName == "lock") {
                            waitUntil([&]() { return !instance->fields["locked"].asBool(); }, "Mutex.lock()");
                            instance->fields["locked"] = RuntimeValue(true);
                            lastValue = RuntimeValue();
                            return;
                        } else if (methodName == "unlock") {
                            instance->fields["locked"] = RuntimeValue(false);
                            interpreterChanged.notify_all();
                            lastValue = RuntimeValue();
                            return;
                        } else if (methodName == "tryLock") {
                            bool wasLocked = instance->fields["locked"].asBool();
                            if (!wasLocked) {
                                instance->fields["locked"] = RuntimeValue(true);
                            }
                            lastValue = RuntimeValue(!wasLocked);
                            return;
                        }
                    }

                    // Handle Channel type methods
                    if (instance->className == "Channel") {
                        if (methodName == "send") {
                            if (args.empty()) error("send() requires a value argument");
                            channelSend(instance, args[0]);
                            lastValue = RuntimeValue(true);
                            return;
                        } else if (methodName == "receive") {
                            // Blocks until a value arrives; None once the channel is closed and empty
                            lastValue = channelReceive(instance);
                            return;
                        } else if (methodName == "close") {
                            channelClose(instance);
                            lastValue = RuntimeValue();
                            return;
                        } else if (methodName == "tryReceive") {
                            // What is waiting, without blocking: Some(value), or None
                            auto& queue = channelQueue(instance);
                            if (queue.empty()) {
                                lastValue = RuntimeValue(std::any(), "void");
                            } else {
                                RuntimeValue value = queue.front();
                                queue.erase(queue.begin());
                                interpreterChanged.notify_all();
                                lastValue = makeOptional(true, value);
                            }
                            return;
                        } else if (methodName == "isClosed") {
                            if (instance->fields.find("closed") != instance->fields.end()) {
                                lastValue = instance->fields["closed"];
                            } else {
                                lastValue = RuntimeValue(false);
                            }
                            return;
                        }
                    }

                    // Handle WorkerPool type methods
                    if (instance->className == "WorkerPool") {
                        if (methodName == "submit") {
                            // Submit a job to the worker pool
                            if (!args.empty()) {
                                int poolId = instance->fields["__poolId"].asInt();
                                if (poolId >= 0 && poolId < static_cast<int>(workerPools.size())) {
                                    auto& pool = workerPools[poolId];
                                    {
                                        std::lock_guard<std::mutex> lock(pool->poolMutex);
                                        pool->jobQueue.push(args[0]);
                                    }
                                    pool->jobAvailable.notify_one();
                                }
                            }
                            lastValue = RuntimeValue();
                            return;
                        } else if (methodName == "close") {
                            // Close the worker pool
                            int poolId = instance->fields["__poolId"].asInt();
                            if (poolId >= 0 && poolId < static_cast<int>(workerPools.size())) {
                                auto& pool = workerPools[poolId];
                                {
                                    std::lock_guard<std::mutex> lock(pool->poolMutex);
                                    pool->closed = true;
                                }
                                pool->jobAvailable.notify_all();

                                // Wait for all workers to finish
                                runUnlocked([&]() {
                                    for (auto& worker : pool->workers) {
                                        if (worker.joinable()) {
                                            worker.join();
                                        }
                                    }
                                });

                                // Close the results channel
                                channelClose(pool->resultsChannel);
                            }
                            lastValue = RuntimeValue();
                            return;
                        } else if (methodName == "results") {
                            // Return the results channel
                            int poolId = instance->fields["__poolId"].asInt();
                            if (poolId >= 0 && poolId < static_cast<int>(workerPools.size())) {
                                lastValue = RuntimeValue(workerPools[poolId]->resultsChannel);
                                return;
                            }
                        }
                    }

                    // Handle Router type methods
                    // (the http module's router, not a user class that happens to share the name)
                    if (instance->className == "Router" && instance->fields.count("__routerId")) {
                        auto& mgr = HttpServerManager::getInstance();
                        int routerId = instance->fields["__routerId"].asInt();

                        if (methodName == "get" || methodName == "post" || methodName == "put" ||
                            methodName == "delete" || methodName == "patch") {
                            if (args.size() >= 2) {
                                std::string pattern = args[0].asString();
                                RuntimeValue& handlerVal = args[1];

                                // Store the handler and get an ID
                                int handlerId = mgr.storeHandler(handlerVal);

                                // Determine HTTP method
                                HttpMethod httpMethod = HttpMethod::GET;
                                if (methodName == "post") httpMethod = HttpMethod::POST;
                                else if (methodName == "put") httpMethod = HttpMethod::PUT;
                                else if (methodName == "delete") httpMethod = HttpMethod::DELETE_;
                                else if (methodName == "patch") httpMethod = HttpMethod::PATCH;

                                // Add route
                                mgr.addRoute(routerId, httpMethod, pattern, handlerId);
                            }
                            lastValue = RuntimeValue(instance);  // Return self for chaining
                            return;
                        } else if (methodName == "use") {
                            // Middleware
                            if (!args.empty()) {
                                int handlerId = mgr.storeHandler(args[0]);
                                mgr.addMiddleware(routerId, handlerId);
                            }
                            lastValue = RuntimeValue(instance);
                            return;
                        } else if (methodName == "group") {
                            // Router group with prefix
                            if (!args.empty()) {
                                std::string prefix = args[0].asString();
                                int newRouterId = mgr.createRouterGroup(routerId, prefix);

                                auto newRouter = std::make_shared<ClassInstance>();
                                newRouter->className = "Router";
                                newRouter->fields["__routerId"] = RuntimeValue(newRouterId);

                                lastValue = RuntimeValue(newRouter);
                                return;
                            }
                        }
                    }

                    // Handle Server type methods
                    if (instance->className == "Server") {
                        auto& mgr = HttpServerManager::getInstance();
                        int serverId = instance->fields["__serverId"].asInt();

                        if (methodName == "listen" || methodName == "listenAndServe") {
                            // listen(port) serves on every interface, listenAndServe(addr, port)
                            // on one. Port 0 asks the system for a free port; `server.port`
                            // holds the port in use once `server.running` is true.
                            requireNetAllowed("http." + methodName);
                            std::string address;
                            int port = 8080;
                            size_t portAt = 0;
                            if (methodName == "listenAndServe") {
                                if (args.size() < 2 || args[0].type != "string") {
                                    error("listenAndServe() requires an address and a port");
                                }
                                address = args[0].asString();
                                portAt = 1;
                            }
                            if (args.size() > portAt) {
                                if (args[portAt].type == "int") port = args[portAt].asInt();
                                else if (args[portAt].type == "double") port = static_cast<int>(args[portAt].asDouble());
                            }
                            std::string problem;
                            int bound = mgr.bindServer(serverId, address, port, problem);
                            if (bound < 0) {
                                std::cerr << problem << std::endl;
                                lastValue = RuntimeValue(false);
                                return;
                            }
                            instance->fields["port"] = RuntimeValue(bound);
                            instance->fields["addr"] = RuntimeValue(address.empty() ? std::string("0.0.0.0") : address);
                            instance->fields["running"] = RuntimeValue(true);
                            interpreterChanged.notify_all();
                            // A program that asked for any free port reads it from server.port
                            if (port != 0) std::cout << "Server listening on port " << bound << std::endl;

                            // Serves until stop()/close(). Goroutines keep running while the
                            // server waits; each request takes the interpreter for its turn
                            runUnlocked([&]() { mgr.serve(serverId, this); });
                            instance->fields["running"] = RuntimeValue(false);
                            lastValue = RuntimeValue(true);
                            return;
                        } else if (methodName == "stop" || methodName == "close") {
                            mgr.stopServer(serverId);
                            lastValue = RuntimeValue();
                            return;
                        }
                    }

                    // Handle Response type methods
                    if (instance->className == "Response") {
                        if (methodName == "status") {
                            if (!args.empty()) {
                                instance->fields["statusCode"] = args[0];
                            }
                            lastValue = RuntimeValue(instance);  // Return self for chaining
                            return;
                        } else if (methodName == "json") {
                            if (!args.empty()) {
                                // Serialize the argument to JSON string
                                std::string jsonStr;
                                extern std::string serializeJsonValue(const std::shared_ptr<ClassInstance>&);
                                extern std::string serializeRuntimeValue(const RuntimeValue&);

                                // Try to get an object (ClassInstance) from various sources
                                std::shared_ptr<ClassInstance> obj = nullptr;

                                if (args[0].type == "object") {
                                    obj = args[0].asObject();
                                } else if (args[0].type == "any" || args[0].type.starts_with("any")) {
                                    // The value might be stored as std::any containing ClassInstance
                                    if (auto* anyPtr = std::get_if<std::any>(&args[0].value)) {
                                        if (anyPtr->type() == typeid(std::shared_ptr<ClassInstance>)) {
                                            obj = std::any_cast<std::shared_ptr<ClassInstance>>(*anyPtr);
                                        }
                                    }
                                }

                                if (obj) {
                                    if (obj->className == "JsonValue") {
                                        jsonStr = serializeJsonValue(obj);
                                    } else {
                                        jsonStr = serializeRuntimeValue(args[0]);
                                    }
                                } else if (args[0].type == "string") {
                                    jsonStr = args[0].asString();
                                } else {
                                    jsonStr = serializeRuntimeValue(args[0]);
                                }
                                instance->fields["body"] = RuntimeValue(jsonStr);
                                // Set content type
                                if (auto* anyPtr = std::get_if<std::any>(&instance->fields["headers"].value)) {
                                    try {
                                        auto headers = std::any_cast<std::unordered_map<std::string, std::any>>(*anyPtr);
                                        headers["Content-Type"] = std::string("application/json");
                                        instance->fields["headers"] = RuntimeValue(std::any(headers), "map<string, string>");
                                    } catch (const std::bad_any_cast&) {
                                        // Headers not in expected format, create new
                                        std::unordered_map<std::string, std::any> headers;
                                        headers["Content-Type"] = std::string("application/json");
                                        instance->fields["headers"] = RuntimeValue(std::any(headers), "map<string, string>");
                                    }
                                }
                            }
                            lastValue = RuntimeValue(instance);
                            return;
                        } else if (methodName == "text") {
                            if (!args.empty()) {
                                instance->fields["body"] = args[0];
                            }
                            lastValue = RuntimeValue(instance);
                            return;
                        } else if (methodName == "html") {
                            if (!args.empty()) {
                                instance->fields["body"] = args[0];
                                if (auto* anyPtr = std::get_if<std::any>(&instance->fields["headers"].value)) {
                                    auto headers = std::any_cast<std::unordered_map<std::string, std::any>>(*anyPtr);
                                    headers["Content-Type"] = std::string("text/html");
                                    instance->fields["headers"] = RuntimeValue(std::any(headers), "map<string, string>");
                                }
                            }
                            lastValue = RuntimeValue(instance);
                            return;
                        } else if (methodName == "setHeader") {
                            if (args.size() >= 2) {
                                std::string key = args[0].asString();
                                std::string value = args[1].asString();
                                if (auto* anyPtr = std::get_if<std::any>(&instance->fields["headers"].value)) {
                                    auto headers = std::any_cast<std::unordered_map<std::string, std::any>>(*anyPtr);
                                    headers[key] = value;
                                    instance->fields["headers"] = RuntimeValue(std::any(headers), "map<string, string>");
                                }
                            }
                            lastValue = RuntimeValue(instance);
                            return;
                        } else if (methodName == "setStatus" || methodName == "sendStatus") {
                            if (!args.empty()) instance->fields["statusCode"] = args[0];
                            if (methodName == "sendStatus") instance->fields["body"] = RuntimeValue(std::string(""));
                            lastValue = RuntimeValue(instance);
                            return;
                        } else if (methodName == "send") {
                            if (!args.empty()) instance->fields["body"] = RuntimeValue(stringify(args[0]));
                            lastValue = RuntimeValue(instance);
                            return;
                        } else if (methodName == "write") {
                            if (!args.empty()) {
                                instance->fields["body"] = RuntimeValue(stringify(instance->fields["body"]) + stringify(args[0]));
                            }
                            lastValue = RuntimeValue(instance);
                            return;
                        } else if (methodName == "redirect") {
                            if (!args.empty()) {
                                instance->fields["statusCode"] = RuntimeValue(302);
                                instance->fields["body"] = RuntimeValue(std::string(""));
                                if (auto* anyPtr = std::get_if<std::any>(&instance->fields["headers"].value)) {
                                    auto headers = std::any_cast<std::unordered_map<std::string, std::any>>(*anyPtr);
                                    headers["Location"] = args[0].asString();
                                    instance->fields["headers"] = RuntimeValue(std::any(headers), "map<string, string>");
                                }
                            }
                            lastValue = RuntimeValue(instance);
                            return;
                        }
                    }

                    // Handle Request type methods
                    if (instance->className == "Request") {
                        if (methodName == "json") {
                            // Parse the request body as JSON and return Result<JsonValue, Error>
                            std::string body = "";
                            if (instance->fields.count("body")) {
                                body = instance->fields["body"].asString();
                            }

                            // Create a Result object
                            auto result = std::make_shared<ClassInstance>();
                            result->className = "Result";

                            if (body.empty()) {
                                // Return error result
                                result->fields["isOk"] = RuntimeValue(false);
                                auto errorObj = std::make_shared<ClassInstance>();
                                errorObj->fields["message"] = RuntimeValue(std::string("Empty request body"));
                                result->fields["error"] = RuntimeValue(errorObj);
                            } else {
                                // Try to parse JSON using SimpleJsonParser
                                try {
                                    // Use the json module's parse function
                                    auto& registry = NativeRegistry::getInstance();
                                    std::vector<std::any> parseArgs = {body};
                                    auto parseResult = registry.getFunction("json", "jsonParse")(parseArgs);

                                    result->fields["isOk"] = RuntimeValue(true);
                                    result->fields["value"] = RuntimeValue(parseResult, "any");
                                    result->fields["error"] = RuntimeValue(std::make_shared<ClassInstance>());
                                } catch (const std::exception& e) {
                                    result->fields["isOk"] = RuntimeValue(false);
                                    auto errorObj = std::make_shared<ClassInstance>();
                                    errorObj->fields["message"] = RuntimeValue(std::string(e.what()));
                                    result->fields["error"] = RuntimeValue(errorObj);
                                }
                            }

                            lastValue = RuntimeValue(result);
                            return;
                        } else if (methodName == "getHeader") {
                            if (!args.empty()) {
                                std::string key = args[0].asString();
                                if (auto* anyPtr = std::get_if<std::any>(&instance->fields["headers"].value)) {
                                    auto headers = std::any_cast<std::unordered_map<std::string, std::any>>(*anyPtr);
                                    if (headers.count(key)) {
                                        lastValue = RuntimeValue(std::any_cast<std::string>(headers[key]));
                                        return;
                                    }
                                }
                            }
                            lastValue = RuntimeValue(std::string(""));
                            return;
                        } else if (methodName == "getParam" || methodName == "param") {
                            if (!args.empty()) {
                                std::string key = args[0].asString();
                                if (auto* anyPtr = std::get_if<std::any>(&instance->fields["params"].value)) {
                                    try {
                                        auto params = std::any_cast<std::unordered_map<std::string, std::any>>(*anyPtr);
                                        if (params.count(key)) {
                                            if (params[key].type() == typeid(std::string)) {
                                                lastValue = RuntimeValue(std::any_cast<std::string>(params[key]));
                                            } else {
                                                lastValue = RuntimeValue(std::string(""));
                                            }
                                            return;
                                        }
                                    } catch (...) {}
                                }
                                // Also check pathParams field
                                if (auto* anyPtr = std::get_if<std::any>(&instance->fields["pathParams"].value)) {
                                    try {
                                        auto params = std::any_cast<std::unordered_map<std::string, std::any>>(*anyPtr);
                                        if (params.count(key)) {
                                            if (params[key].type() == typeid(std::string)) {
                                                lastValue = RuntimeValue(std::any_cast<std::string>(params[key]));
                                            } else {
                                                lastValue = RuntimeValue(std::string(""));
                                            }
                                            return;
                                        }
                                    } catch (...) {}
                                }
                            }
                            lastValue = RuntimeValue(std::string(""));
                            return;
                        } else if (methodName == "getQuery") {
                            if (!args.empty()) {
                                std::string key = args[0].asString();
                                if (auto* anyPtr = std::get_if<std::any>(&instance->fields["queryParams"].value)) {
                                    auto params = std::any_cast<std::unordered_map<std::string, std::any>>(*anyPtr);
                                    if (params.count(key)) {
                                        lastValue = RuntimeValue(std::any_cast<std::string>(params[key]));
                                        return;
                                    }
                                }
                            }
                            lastValue = RuntimeValue(std::string(""));
                            return;
                        }
                    }

                    // Handle Time type methods
                    if (instance->className == "Time") {
                        if (methodName == "unix") {
                            // Return timestamp in seconds
                            if (instance->fields.count("timestamp")) {
                                int secs = instance->fields["timestamp"].asInt();
                                lastValue = RuntimeValue(secs);
                            } else {
                                lastValue = RuntimeValue(0);
                            }
                            return;
                        }
                    }

                    // A field that holds a function value: obj.callback(x)
                    {
                        auto fieldIt = instance->fields.find(methodName);
                        if (fieldIt != instance->fields.end() && fieldIt->second.type == "function") {
                            lastValue = executeCallback(fieldIt->second, args);
                            return;
                        }
                    }

                    // Find the method in the class or the nearest ancestor that defines it
                    std::string ownerClass;
                    if (FunctionDecl* method = findMethod(instance->className, methodName, &ownerClass)) {
                        lastValue = callMethod(instance, method, ownerClass, args);
                        return;
                    }

                    error("Undefined method: " + instance->className + "::" + methodName);
                    return;
                }

                // Handle module calls (both user-defined and native)
                if (leftValue.type == "module") {
                    if (auto* leftVar = dynamic_cast<VariableExpr*>(binExpr->left.get())) {
                        std::string moduleName = leftVar->name.lexeme;

                        if (moduleName == "async" && callAsyncModule(methodName, args)) return;
                        if (callStdModule(moduleName, methodName, args)) return;

                        // Special handling for concurrent module functions that need interpreter access
                        if (moduleName == "concurrent") {
                            if (methodName == "go") {
                                // concurrent.go(closure) - spawn a goroutine
                                if (!args.empty() && args[0].type == "function") {
                                    spawnGoroutine(args[0]);
                                    lastValue = RuntimeValue();
                                    return;
                                }
                                error("concurrent.go() requires a function argument");
                                return;
                            } else if (methodName == "newWorkerPool") {
                                // concurrent.newWorkerPool(numWorkers, workerFunc)
                                if (args.size() >= 2 && args[0].type == "int" && args[1].type == "function") {
                                    lastValue = createWorkerPool(args[0].asInt(), args[1]);
                                    return;
                                }
                                error("concurrent.newWorkerPool() requires (int numWorkers, function workerFunc)");
                                return;
                            } else if (methodName == "pipeline") {
                                // concurrent.pipeline(inputChannel, [stage1, stage2, ...])
                                if (args.size() >= 2) {
                                    std::vector<RuntimeValue> stages;
                                    // Extract stages from array argument
                                    if (auto* anyPtr = std::get_if<std::any>(&args[1].value)) {
                                        try {
                                            auto stageVec = std::any_cast<std::vector<RuntimeValue>>(*anyPtr);
                                            stages = stageVec;
                                        } catch (...) {
                                            // Try as vector of closures stored differently
                                        }
                                    }
                                    if (!stages.empty()) {
                                        lastValue = createPipeline(args[0], stages);
                                        return;
                                    }
                                }
                                error("concurrent.pipeline() requires (channel input, array stages)");
                                return;
                            }
                        }

                        // FIRST: Check if it's a native function
                        auto& registry = NativeRegistry::getInstance();
                        if (registry.isNative(moduleName, methodName)) {
                            lastValue = evaluateNativeCall(moduleName, methodName, args);
                            return;
                        }

                        // SECOND: Check if it's a user-defined module function
                        if (moduleFunctions.count(moduleName) &&
                            moduleFunctions.at(moduleName).count(methodName)) {
                            FunctionDecl& funcDeclRef = moduleFunctions.at(moduleName).at(methodName).get();
                            lastValue = callModuleFunction(moduleName, methodName, args, &funcDeclRef);
                            return;
                        }

                        // THIRD: a class the module declares: models.User("ada")
                        if (classes.count(methodName)) {
                            lastValue = instantiateClass(methodName, args);
                            return;
                        }

                        // Function not found
                        error("Undefined function: " + moduleName + "::" + methodName);
                        return;
                    }
                }

                // None answers the Optional questions; anything else on None is an error
                if (!isStaticType && leftValue.type == "void") {
                    if (methodName == "isSome") { lastValue = RuntimeValue(false); return; }
                    if (methodName == "isNone") { lastValue = RuntimeValue(true); return; }
                    if (methodName == "unwrapOr") {
                        if (args.empty()) error("unwrapOr() requires a default value argument");
                        lastValue = args[0];
                        return;
                    }
                    if (methodName == "unwrap") error("unwrap() called on None");
                    error("Cannot call method '" + methodName + "' on None");
                }

                // Every value has toString()
                if (!isStaticType && methodName == "toString" && args.empty() &&
                    (leftValue.type == "int" || leftValue.type == "double" || leftValue.type == "bool" ||
                     leftValue.type == "char" || leftValue.type == "string" || isWideInt(leftValue))) {
                    lastValue = RuntimeValue(stringify(leftValue));
                    return;
                }

                // A function value read through a field or module is called like any other
                if (!isStaticType && leftValue.type != "module" && leftValue.type != "function" &&
                    leftValue.type != "any") {
                    error("Cannot call method '" + methodName + "' on a value of type " + leftValue.type);
                }

                // Handle static type method calls (Result.err, Result.ok, Optional.some, Optional.none)
                if (auto* leftVar = dynamic_cast<VariableExpr*>(binExpr->left.get())) {
                    std::string typeName = leftVar->name.lexeme;

                    // Result type static methods
                    if (typeName == "Result" && (methodName == "ok" || methodName == "err")) {
                        // Result.ok(v) / Result.err(e): same values as Ok(v) / Err(e)
                        RuntimeValue payload = !args.empty() ? args[0]
                            : methodName == "ok" ? RuntimeValue(std::any(), "any")
                                                 : RuntimeValue(std::string("Unknown error"));
                        lastValue = makeResult(methodName == "ok", payload);
                        return;
                    }
                    if (typeName == "Result") {
                        if (methodName == "err") {
                            // Result.err(message) - create error result
                            auto result = std::make_shared<ClassInstance>();
                            result->className = "Result";
                            result->fields["value"] = RuntimeValue(std::any(), "any");
                            result->fields["isOk"] = RuntimeValue(false);

                            auto errorObj = std::make_shared<ClassInstance>();
                            errorObj->className = "Error";
                            if (!args.empty()) {
                                errorObj->fields["message"] = args[0];
                            } else {
                                errorObj->fields["message"] = RuntimeValue(std::string("Unknown error"));
                            }
                            result->fields["error"] = RuntimeValue(errorObj);

                            lastValue = RuntimeValue(result);
                            return;
                        } else if (methodName == "ok") {
                            // Result.ok(value) - create success result
                            auto result = std::make_shared<ClassInstance>();
                            result->className = "Result";
                            if (!args.empty()) {
                                result->fields["value"] = args[0];
                            } else {
                                result->fields["value"] = RuntimeValue(std::any(), "any");
                            }
                            result->fields["isOk"] = RuntimeValue(true);

                            auto errorObj = std::make_shared<ClassInstance>();
                            errorObj->className = "Error";
                            errorObj->fields["message"] = RuntimeValue(std::string(""));
                            result->fields["error"] = RuntimeValue(errorObj);

                            lastValue = RuntimeValue(result);
                            return;
                        }
                    }

                    // Optional type static methods
                    if (typeName == "Optional") {
                        if (methodName == "some") {
                            // Optional.some(value) - create Some optional
                            auto optional = std::make_shared<ClassInstance>();
                            optional->className = "Optional";
                            optional->fields["hasValue"] = RuntimeValue(true);
                            if (!args.empty()) {
                                optional->fields["value"] = args[0];
                            } else {
                                optional->fields["value"] = RuntimeValue(std::any(), "any");
                            }
                            lastValue = RuntimeValue(optional);
                            return;
                        } else if (methodName == "none") {
                            // Optional.none() - create None optional
                            auto optional = std::make_shared<ClassInstance>();
                            optional->className = "Optional";
                            optional->fields["hasValue"] = RuntimeValue(false);
                            optional->fields["value"] = RuntimeValue(std::any(), "any");
                            lastValue = RuntimeValue(optional);
                            return;
                        }
                    }
                }
            }
        }
    }

    // Check for closure/first-class function call
    bool isClosure = false;
    RuntimeValue closureValue;
    
    // A variable holding a function value, or any other expression that yields one
    // (`makeAdder(2)(3)`, `handlers[0](x)`). Declared functions go through the lookup below.
    if (auto* calleeVar = dynamic_cast<VariableExpr*>(expr.callee.get())) {
        if (RuntimeValue* held = currentEnv->find(calleeVar->name.lexeme)) {
            if (held->type == "function") {
                closureValue = *held;
                isClosure = true;
            }
        }
    } else if (!dynamic_cast<BinaryExpr*>(expr.callee.get())) {
        expr.callee->accept(*this);
        closureValue = lastValue;
        if (closureValue.type != "function") {
            error("Attempt to call a value of type " + closureValue.type + ", which is not a function");
        }
        isClosure = true;
    }

    if (isClosure) {
        // Evaluate arguments
        std::vector<RuntimeValue> args = evaluateArguments(expr);

        lastValue = executeCallback(closureValue, args);
        return;
    }

    // Regular function call
    if (auto* varExpr = dynamic_cast<VariableExpr*>(expr.callee.get())) {
        std::string functionName = varExpr->name.lexeme;

        // Evaluate arguments
        std::vector<RuntimeValue> args = evaluateArguments(expr);

        // Check if this is a prelude function (auto-imported)
        auto& registry = NativeRegistry::getInstance();
        if (registry.isNative("prelude", functionName)) {
            lastValue = evaluateNativeCall("prelude", functionName, args);
            return;
        }

        // Check if this is a class instantiation
        if (classes.count(functionName)) {
            lastValue = instantiateClass(functionName, args);
            return;
        }

        // A std function the interpreter implements itself, named without its module
        // (inside the module, or after `use`), unless the program defines the name
        auto own = functions.find(functionName);
        bool definedHere = own != functions.end() && own->second.body && own->second.body->get() &&
                           !own->second.body->get()->empty();
        if (!definedHere) {
            for (const auto& [modName, declared] : moduleFunctions) {
                auto found = declared.find(functionName);
                if (found == declared.end() || found->second.get().body) continue;
                if ((modName == "async" && callAsyncModule(functionName, args)) ||
                    callStdModule(modName, functionName, args)) {
                    return;
                }
            }
        }

        // Check if this is a native function in the current executing module first
        if (!currentExecutingModule.empty() && registry.isNative(currentExecutingModule, functionName)) {
            lastValue = evaluateNativeCall(currentExecutingModule, functionName, args);
            return;
        }

        // If we're executing within a module, check if the function exists in that module
        if (!currentExecutingModule.empty() &&
            moduleFunctions.count(currentExecutingModule) &&
            moduleFunctions.at(currentExecutingModule).count(functionName)) {
            FunctionDecl& funcDeclRef = moduleFunctions.at(currentExecutingModule).at(functionName).get();
            lastValue = callModuleFunction(currentExecutingModule, functionName, args, &funcDeclRef);
            return;
        }

        // If we're loading a module, check if the function exists in that module
        // (for module initialization code like `var x = myFunction()`)
        if (!currentModuleName.empty() &&
            moduleFunctions.count(currentModuleName) &&
            moduleFunctions.at(currentModuleName).count(functionName)) {
            FunctionDecl& funcDeclRef = moduleFunctions.at(currentModuleName).at(functionName).get();
            lastValue = callModuleFunction(currentModuleName, functionName, args, &funcDeclRef);
            return;
        }

        // The program's own function comes before a std native that happens to have its name
        if (currentExecutingModule.empty() && currentModuleName.empty() && programFunctions.count(functionName)) {
            lastValue = callFunction(functionName, args);
            return;
        }

        // Check if this is a native function in any loaded module
        // (handles __gui_* calls from init.st native declarations)
        for (const auto& [modName, modFuncs] : moduleFunctions) {
            if (modFuncs.count(functionName) && registry.isNative(modName, functionName)) {
                lastValue = evaluateNativeCall(modName, functionName, args);
                return;
            }
        }

        // Call user-defined function
        lastValue = callFunction(functionName, args);
    }
}

static RuntimeValue anyToRuntimeValue(const std::any& v);

// Converts a value stored untyped (map literal entries) back into a RuntimeValue.
static RuntimeValue anyToRuntimeValue(const std::any& v) {
    if (!v.has_value()) return RuntimeValue();
    if (v.type() == typeid(int)) return RuntimeValue(std::any_cast<int>(v));
    if (v.type() == typeid(double)) return RuntimeValue(std::any_cast<double>(v));
    if (v.type() == typeid(std::string)) return RuntimeValue(std::any_cast<std::string>(v));
    if (v.type() == typeid(char)) return RuntimeValue(std::any_cast<char>(v));
    if (v.type() == typeid(bool)) return RuntimeValue(std::any_cast<bool>(v));
    if (v.type() == typeid(std::shared_ptr<ClassInstance>)) return RuntimeValue(std::any_cast<std::shared_ptr<ClassInstance>>(v));
    if (v.type() == typeid(std::vector<int>)) return RuntimeValue(v, "array<int>");
    if (v.type() == typeid(std::vector<std::string>)) return RuntimeValue(v, "array<string>");
    if (v.type() == typeid(std::vector<double>)) return RuntimeValue(v, "array<double>");
    if (v.type() == typeid(std::vector<RuntimeValue>)) return RuntimeValue(v, "array<any>");
    if (v.type() == typeid(std::unordered_map<std::string, std::any>)) return RuntimeValue(v, "map<string,any>");
    if (v.type() == typeid(std::unordered_map<std::string, std::string>)) return RuntimeValue(v, "map<string,string>");
    if (v.type() == typeid(std::shared_ptr<Interpreter::Closure>)) return RuntimeValue(v, "function");
    return RuntimeValue(v, "any");
}

// True for an expression that can be evaluated again without side effects and names a
// place a value lives in: a variable, a field of one, or an element of one.
static bool isPlaceExpr(Expr* expr) {
    if (dynamic_cast<VariableExpr*>(expr)) return true;
    if (auto* dot = dynamic_cast<BinaryExpr*>(expr)) {
        return dot->op.type == TokenType::DOT && dynamic_cast<VariableExpr*>(dot->right.get()) &&
               isPlaceExpr(dot->left.get());
    }
    if (auto* index = dynamic_cast<IndexExpr*>(expr)) {
        Expr* key = index->index.get();
        return isPlaceExpr(index->object.get()) &&
               (dynamic_cast<LiteralExpr*>(key) || dynamic_cast<VariableExpr*>(key));
    }
    return false;
}

// Arrays and maps are values: after a mutating method (push, set, remove, ...) worked on
// a copy, the result is written back to the variable, field or element it was read from.
// A receiver that is not a place (a literal, a call result) has nothing to update.
void Interpreter::storeReceiver(Expr* receiver, const RuntimeValue& value) {
    if (!isPlaceExpr(receiver)) return;
    if (auto* variable = dynamic_cast<VariableExpr*>(receiver)) {
        if (RuntimeValue* slot = currentEnv->find(variable->name.lexeme)) *slot = value;
        return;
    }
    RuntimeValue saved = lastValue;
    assignTo(receiver, value);
    lastValue = saved;
}

// Array methods that work on any element type. Returns false if `method` is not one.
// Sets `mutated` when `receiver` was changed and must be stored back.
bool Interpreter::callArrayMethod(RuntimeValue& receiver, const std::string& method,
                                  const std::vector<RuntimeValue>& args, bool& mutated) {
    if (method == "length") {
        int size = arraySize(receiver);
        if (size < 0) return false;
        lastValue = RuntimeValue(size);
        return true;
    }
    if (method == "isEmpty") {
        int size = arraySize(receiver);
        if (size < 0) return false;
        lastValue = RuntimeValue(size == 0);
        return true;
    }

    std::vector<RuntimeValue> elements;
    if (!arrayElements(receiver, elements)) return false;

    auto needArgs = [&](size_t count, const char* what) {
        if (args.size() < count) error(method + "() requires " + what);
    };
    auto asBool = [&](const RuntimeValue& v) {
        if (!std::holds_alternative<bool>(v.value)) {
            error(method + " callback must return a bool, got " + v.type);
        }
        return std::get<bool>(v.value);
    };
    // first()/last() of an empty array, and find() without a match, give None
    auto emptyElement = []() { return RuntimeValue(std::any(), "void"); };

    if (method == "first") {
        lastValue = elements.empty() ? emptyElement() : elements.front();
        return true;
    }
    if (method == "last") {
        lastValue = elements.empty() ? emptyElement() : elements.back();
        return true;
    }
    if (method == "push" || method == "add") {
        needArgs(1, "a value argument");
        elements.push_back(args[0]);
        receiver = makeArray(elements, receiver.type);
        mutated = true;
        lastValue = RuntimeValue();
        return true;
    }
    if (method == "pop") {
        if (elements.empty()) error("pop() called on an empty array");
        RuntimeValue last = elements.back();
        elements.pop_back();
        receiver = makeArray(elements, receiver.type);
        mutated = true;
        lastValue = last;
        return true;
    }
    if (method == "clear") {
        receiver = makeArray({}, receiver.type);
        mutated = true;
        lastValue = RuntimeValue();
        return true;
    }
    if (method == "contains") {
        needArgs(1, "a value argument");
        bool found = false;
        for (const auto& e : elements) {
            if (valuesEqual(e, args[0])) { found = true; break; }
        }
        lastValue = RuntimeValue(found);
        return true;
    }
    if (method == "indexOf") {
        needArgs(1, "a value argument");
        int found = -1;
        for (size_t i = 0; i < elements.size(); ++i) {
            if (valuesEqual(elements[i], args[0])) { found = static_cast<int>(i); break; }
        }
        lastValue = RuntimeValue(found);
        return true;
    }
    if (method == "clone" || method == "copy") {
        lastValue = makeArray(elements, receiver.type);
        return true;
    }
    if (method == "reverse") {
        std::reverse(elements.begin(), elements.end());
        lastValue = makeArray(elements, receiver.type);
        return true;
    }
    if (method == "join") {
        std::string separator = ",";
        if (!args.empty()) {
            if (args[0].type != "string") error("join() separator must be a string, got " + args[0].type);
            separator = args[0].asString();
        }
        std::string joined;
        for (size_t i = 0; i < elements.size(); ++i) {
            if (i > 0) joined += separator;
            joined += stringify(elements[i]);
        }
        lastValue = RuntimeValue(joined);
        return true;
    }
    if (method == "slice") {
        // slice(start[, end]): the elements from start up to, not including, end
        needArgs(1, "a start index");
        int size = static_cast<int>(elements.size());
        if (args[0].type != "int" || (args.size() > 1 && args[1].type != "int")) {
            error("slice() indices must be ints");
        }
        int start = args[0].asInt();
        int end = args.size() > 1 ? args[1].asInt() : size;
        if (start < 0 || end > size || start > end) {
            error("slice(" + std::to_string(start) + ", " + std::to_string(end) +
                  ") is out of range for an array of length " + std::to_string(size));
        }
        std::vector<RuntimeValue> part(elements.begin() + start, elements.begin() + end);
        lastValue = makeArray(part, receiver.type);
        return true;
    }
    if (method == "forEach") {
        needArgs(1, "a callback");
        for (const auto& e : elements) executeCallback(args[0], {e});
        lastValue = RuntimeValue();
        return true;
    }
    if (method == "map") {
        needArgs(1, "a callback");
        std::vector<RuntimeValue> results;
        results.reserve(elements.size());
        for (const auto& e : elements) results.push_back(executeCallback(args[0], {e}));
        lastValue = makeArray(results, receiver.type);
        return true;
    }
    if (method == "filter") {
        needArgs(1, "a callback");
        std::vector<RuntimeValue> kept;
        for (const auto& e : elements) {
            if (asBool(executeCallback(args[0], {e}))) kept.push_back(e);
        }
        lastValue = makeArray(kept, receiver.type);
        return true;
    }
    if (method == "find") {
        // The first element the callback accepts, or None
        needArgs(1, "a callback");
        RuntimeValue found;
        for (const auto& e : elements) {
            if (asBool(executeCallback(args[0], {e}))) { found = e; break; }
        }
        lastValue = found;
        return true;
    }
    if (method == "reduce") {
        // reduce(callback, initial): callback receives (accumulator, item)
        needArgs(2, "a callback and an initial value");
        RuntimeValue acc = args[1];
        for (const auto& e : elements) acc = executeCallback(args[0], {acc, e});
        lastValue = acc;
        return true;
    }
    if (method == "sort") {
        // A sorted copy: numbers ascending, strings in byte order
        bool numbers = true, strings = true;
        for (const auto& e : elements) {
            if (e.type != "int" && e.type != "double") numbers = false;
            if (e.type != "string") strings = false;
        }
        if (!numbers && !strings) error("sort() needs an array of numbers or an array of strings");
        if (numbers) {
            auto number = [](const RuntimeValue& v) {
                if (auto* i = std::get_if<int>(&v.value)) return static_cast<double>(*i);
                return std::get<double>(v.value);
            };
            std::stable_sort(elements.begin(), elements.end(),
                             [&](const RuntimeValue& a, const RuntimeValue& b) { return number(a) < number(b); });
        } else {
            std::stable_sort(elements.begin(), elements.end(), [](const RuntimeValue& a, const RuntimeValue& b) {
                return std::get<std::string>(a.value) < std::get<std::string>(b.value);
            });
        }
        lastValue = makeArray(elements, receiver.type);
        return true;
    }
    return false;
}

// Map methods that work on every map storage (literal maps hold values of any type;
// natives produce string-to-string maps). Returns false if `method` is not one.
bool Interpreter::callMapMethod(RuntimeValue& receiver, const std::string& method,
                                const std::vector<RuntimeValue>& args, bool& mutated) {
    auto* anyPtr = std::get_if<std::any>(&receiver.value);
    if (!anyPtr) return false;
    auto* anyMap = std::any_cast<std::unordered_map<std::string, std::any>>(anyPtr);
    auto* stringMap = std::any_cast<std::unordered_map<std::string, std::string>>(anyPtr);
    auto* intMap = std::any_cast<std::unordered_map<std::string, int>>(anyPtr);
    if (!anyMap && !stringMap && !intMap) return false;

    auto key = [&]() -> std::string {
        if (args.empty()) error(method + "() requires a key argument");
        if (args[0].type == "string") return args[0].asString();
        if (args[0].type == "int") return std::to_string(args[0].asInt());
        if (args[0].type == "char") return std::string(1, args[0].asChar());
        error("Map key must be a string, got " + args[0].type);
        return "";
    };
    size_t size = anyMap ? anyMap->size() : stringMap ? stringMap->size() : intMap->size();

    if (method == "has" || method == "containsKey") {
        std::string k = key();
        lastValue = RuntimeValue(anyMap ? anyMap->count(k) > 0 : stringMap ? stringMap->count(k) > 0 : intMap->count(k) > 0);
        return true;
    }
    if (method == "length" || method == "size") {
        lastValue = RuntimeValue(static_cast<int>(size));
        return true;
    }
    if (method == "isEmpty") {
        lastValue = RuntimeValue(size == 0);
        return true;
    }
    if (method == "set" || method == "put") {
        if (args.size() < 2) error(method + "() requires a key and a value");
        storeElement(receiver, RuntimeValue(key()), args[1]);
        mutated = true;
        lastValue = RuntimeValue();
        return true;
    }
    if (method == "remove") {
        std::string k = key();
        size_t removed = anyMap ? anyMap->erase(k) : stringMap ? stringMap->erase(k) : intMap->erase(k);
        mutated = removed > 0;
        lastValue = RuntimeValue(removed > 0);
        return true;
    }
    if (method == "clear") {
        if (anyMap) anyMap->clear();
        else if (stringMap) stringMap->clear();
        else intMap->clear();
        mutated = true;
        lastValue = RuntimeValue();
        return true;
    }
    if (method == "containsValue" || method == "hasValue") {
        if (args.empty()) error(method + "() requires a value argument");
        std::vector<std::pair<std::string, RuntimeValue>> entries;
        mapEntries(receiver, entries);
        bool found = false;
        for (const auto& entry : entries) found = found || valuesEqual(entry.second, args[0]);
        lastValue = RuntimeValue(found);
        return true;
    }
    if (method == "merge") {
        // Adds the entries of another map; on a shared key the other map's value wins
        std::vector<std::pair<std::string, RuntimeValue>> entries;
        if (args.empty() || !mapEntries(args[0], entries)) error("merge() requires a map argument");
        for (const auto& entry : entries) {
            storeElement(receiver, RuntimeValue(entry.first), entry.second);
        }
        mutated = true;
        lastValue = receiver;
        return true;
    }
    if (method == "keys" || method == "values") {
        // In key order, so output and iteration are deterministic
        std::vector<std::pair<std::string, RuntimeValue>> entries;
        mapEntries(receiver, entries);
        std::vector<RuntimeValue> items;
        for (const auto& entry : entries) {
            items.push_back(method == "keys" ? mapKey(receiver, entry.first) : entry.second);
        }
        if (method == "keys") lastValue = makeArray(items, hasIntKeys(receiver) ? "array<int>" : "array<string>");
        else lastValue = makeArray(items, stringMap ? "array<string>" : intMap ? "array<int>" : "array<any>");
        return true;
    }
    if (method == "get" || method == "getOrDefault" || method == "getOr") {
        // get(key) is an Optional: Some(value), or None when the key is absent
        std::string k = key();
        std::vector<std::pair<std::string, RuntimeValue>> entries;
        mapEntries(receiver, entries);
        const RuntimeValue* found = nullptr;
        for (const auto& entry : entries) {
            if (entry.first == k) found = &entry.second;
        }
        if (method == "get") {
            lastValue = found ? makeOptional(true, *found) : RuntimeValue(std::any(), "void");
        } else {
            if (args.size() < 2) error(method + "() requires a key and a default value");
            lastValue = found ? *found : args[1];
        }
        return true;
    }
    if (method == "entries" || method == "first" || method == "last") {
        // Pairs (first: key, second: value) in key order, the order a `for` loop uses
        std::vector<std::pair<std::string, RuntimeValue>> entries;
        mapEntries(receiver, entries);
        auto pairOf = [&](const std::pair<std::string, RuntimeValue>& entry) {
            auto pair = std::make_shared<ClassInstance>();
            pair->className = "Pair";
            pair->fields["first"] = mapKey(receiver, entry.first);
            pair->fields["second"] = entry.second;
            return RuntimeValue(pair);
        };
        if (method == "entries") {
            std::vector<RuntimeValue> items;
            for (const auto& entry : entries) items.push_back(pairOf(entry));
            lastValue = makeArray(items, "array<any>");
        } else if (entries.empty()) {
            lastValue = RuntimeValue(std::any(), "void");
        } else {
            lastValue = makeOptional(true, pairOf(method == "first" ? entries.front() : entries.back()));
        }
        return true;
    }
    return false;
}

// True if `value` is of the type written as `typeName` in `is T` and `catch (e: T)`.
bool Interpreter::valueIsType(const RuntimeValue& subject, const std::string& typeName) {
    size_t generic = typeName.find('<');
    std::string baseName = generic == std::string::npos ? typeName : typeName.substr(0, generic);
    size_t dot = baseName.rfind('.');
    std::string shortName = dot == std::string::npos ? baseName : baseName.substr(dot + 1);

    if (baseName == "any") return true;
    if (baseName == "int" || baseName == "i8" || baseName == "i16" || baseName == "i32" || baseName == "i64" ||
        baseName == "u8" || baseName == "u16" || baseName == "u32" || baseName == "u64" ||
        baseName == "usize" || baseName == "isize") return subject.type == "int";
    if (baseName == "float" || baseName == "double" || baseName == "f32" || baseName == "f64") return subject.type == "double";
    if (baseName == "string") return subject.type == "string";
    if (baseName == "bool") return subject.type == "bool";
    if (baseName == "char") return subject.type == "char";
    if (baseName == "array" || baseName == "Array") return subject.type.starts_with("array");
    if (baseName == "map" || baseName == "Map") return subject.type.starts_with("map");
    if (baseName == "void" || baseName == "nil" || baseName == "null" || baseName == "None") return subject.type == "void";
    if (baseName == "Function" || baseName == "function") return subject.type == "function";
    if (auto* objPtr = std::get_if<std::shared_ptr<ClassInstance>>(&subject.value)) {
        if (!*objPtr) return false;
        const std::string& cls = (*objPtr)->className;
        if (cls == baseName || cls == shortName) return true;
        // Enum variant with payload: class name is "Enum.Variant"; `is Enum` matches too
        if (cls.rfind(baseName + ".", 0) == 0) return true;
        // The superclass and every interface, at any distance
        for (const auto& ancestor : lineage(cls)) {
            if (ancestor == baseName || ancestor == shortName) return true;
            // A parent the program does not declare itself (the built-in Error)
            for (const auto& parent : classes[ancestor].parentNames) {
                if (parent == baseName || parent == shortName) return true;
            }
        }
    }
    return false;
}

// True for an expression whose evaluation only reads: literals, variables, fields,
// elements, arithmetic and comparisons, and strings interpolating such. It calls nothing
// and assigns nothing, so it cannot change a variable while it is evaluated.
static bool onlyReads(Expr* expr) {
    if (!expr) return false;
    if (dynamic_cast<LiteralExpr*>(expr) || dynamic_cast<VariableExpr*>(expr)) return true;
    if (auto* group = dynamic_cast<GroupingExpr*>(expr)) return onlyReads(group->expression.get());
    if (auto* index = dynamic_cast<IndexExpr*>(expr)) return onlyReads(index->object.get()) && onlyReads(index->index.get());
    if (auto* text = dynamic_cast<InterpolatedStringExpr*>(expr)) {
        for (const auto& part : text->parts) {
            if (part.isExpression && !onlyReads(part.expression.get())) return false;
        }
        return true;
    }
    if (auto* binary = dynamic_cast<BinaryExpr*>(expr)) {
        switch (binary->op.type) {
            case TokenType::PLUS: case TokenType::MINUS: case TokenType::STAR: case TokenType::SLASH:
            case TokenType::PERCENT: case TokenType::EQUAL_EQUAL: case TokenType::BANG_EQUAL:
            case TokenType::LESS: case TokenType::LESS_EQUAL: case TokenType::GREATER: case TokenType::GREATER_EQUAL:
            case TokenType::AND: case TokenType::OR:
                return onlyReads(binary->left.get()) && onlyReads(binary->right.get());
            case TokenType::DOT:
                return dynamic_cast<VariableExpr*>(binary->right.get()) && onlyReads(binary->left.get());
            default:
                return false;
        }
    }
    return false;
}

// The array or map a plain variable holds, where it is stored; nullptr for anything else
static RuntimeValue* containerSlot(Interpreter::Environment& env, Expr* object) {
    auto* variable = dynamic_cast<VariableExpr*>(object);
    if (!variable || variable->narrowed) return nullptr;
    RuntimeValue* slot = env.find(variable->name.lexeme);
    if (!slot || !std::holds_alternative<std::any>(slot->value)) return nullptr;
    if (!slot->type.starts_with("array") && !slot->type.starts_with("map")) return nullptr;
    return slot;
}

// xs.length(), xs.isEmpty() and xs.push(value) on an array held by a variable, done where
// the array is stored. The general path copies the array out of the variable and, for
// push, back into it: the same result, at the cost of the whole array every time.
// Returns false, having done nothing, for anything it does not handle.
bool Interpreter::callOnArrayInPlace(VariableExpr& receiver, const std::string& method, CallExpr& expr) {
    bool measures = (method == "length" || method == "isEmpty") && expr.arguments.empty();
    bool appends = (method == "push" || method == "add") && expr.arguments.size() == 1 &&
                   onlyReads(expr.arguments[0].get());
    bool named = false; // a named argument is left to the general path, which reports it
    for (const auto& name : expr.argNames) named = named || !name.empty();
    if (named || (!measures && !appends)) return false;
    RuntimeValue* slot = containerSlot(*currentEnv, &receiver);
    if (!slot || !slot->type.starts_with("array")) return false;
    auto* held = std::get_if<std::any>(&slot->value);
    if (measures) {
        int size = arraySize(*slot);
        if (size < 0) return false;
        lastValue = method == "length" ? RuntimeValue(size) : RuntimeValue(size == 0);
        return true;
    }
    expr.arguments[0]->accept(*this);
    const RuntimeValue& value = lastValue;
    // Only when the value is of the array's own element type: anything else (a conversion,
    // an error, an array that changes its element type) is the general path's business
    if (auto* ints = std::any_cast<std::vector<int>>(held)) {
        if (value.type != "int" || !std::holds_alternative<int>(value.value)) return false;
        ints->push_back(std::get<int>(value.value));
    } else if (auto* strings = std::any_cast<std::vector<std::string>>(held)) {
        if (value.type != "string" || !std::holds_alternative<std::string>(value.value)) return false;
        strings->push_back(std::get<std::string>(value.value));
    } else if (auto* doubles = std::any_cast<std::vector<double>>(held)) {
        if (value.type != "double" || !std::holds_alternative<double>(value.value)) return false;
        doubles->push_back(std::get<double>(value.value));
    } else {
        return false;
    }
    lastValue = RuntimeValue(std::any(), "void");
    return true;
}

void Interpreter::visit(IndexExpr& expr) {
    // xs[i] and m[key] on a variable, with an index that only reads: the element is read
    // from where the array or map is stored, without copying the whole of it first
    if (onlyReads(expr.index.get())) {
        if (RuntimeValue* slot = containerSlot(*currentEnv, expr.object.get())) {
            expr.index->accept(*this);
            RuntimeValue indexValue = lastValue;
            indexInto(*slot, indexValue);
            return;
        }
    }
    // Evaluate the object being indexed
    expr.object->accept(*this);
    RuntimeValue arrayValue = lastValue;

    // Evaluate the index
    expr.index->accept(*this);
    RuntimeValue indexValue = lastValue;

    indexInto(arrayValue, indexValue);
}

// Reads container[index] into lastValue.
void Interpreter::indexInto(RuntimeValue& arrayValue, const RuntimeValue& indexValue) {
    // s[i] on a string is its i-th character (code point). ASCII characters are chars;
    // a character outside ASCII does not fit a char and comes back as a one-character string.
    if (arrayValue.type == "string" && std::holds_alternative<std::string>(arrayValue.value)) {
        if (indexValue.type != "int") error("String index must be an int, got " + indexValue.type);
        const std::string& text = std::get<std::string>(arrayValue.value);
        int idx = indexValue.asInt();
        std::string character;
        if (idx < 0 || !utf8CharAt(text, idx, character)) {
            error("String index out of bounds: " + std::to_string(idx));
        }
        lastValue = character.size() == 1 ? RuntimeValue(character[0]) : RuntimeValue(character);
        return;
    }

    // Check if this is an array type
    if (arrayValue.type.starts_with("array")) {
        // Extract the std::any containing the vector
        if (auto* anyPtr = std::get_if<std::any>(&arrayValue.value)) {
            // Get the index as an integer
            int idx = indexValue.asInt();

            // Try to cast to vector<string> (most common from split)
            if (arrayValue.type == "array<string>") {
                try {
                    auto& vec = std::any_cast<std::vector<std::string>&>(*anyPtr);
                    if (idx >= 0 && idx < static_cast<int>(vec.size())) {
                        lastValue = RuntimeValue(vec[idx]);
                        return;
                    } else {
                        error("Array index out of bounds: " + std::to_string(idx));
                    }
                } catch (const std::bad_any_cast&) {
                    error("Internal error: Failed to cast array value");
                }
            } else if (arrayValue.type == "array<int>") {
                try {
                    auto& vec = std::any_cast<std::vector<int>&>(*anyPtr);
                    if (idx >= 0 && idx < static_cast<int>(vec.size())) {
                        lastValue = RuntimeValue(vec[idx]);
                        return;
                    } else {
                        error("Array index out of bounds: " + std::to_string(idx));
                    }
                } catch (const std::bad_any_cast&) {
                    error("Internal error: Failed to cast int array value");
                }
            }
            // Other element types
            auto checkBounds = [&](size_t size) {
                if (idx < 0 || idx >= static_cast<int>(size)) {
                    error("Array index out of bounds: " + std::to_string(idx));
                }
            };
            if (auto* doubles = std::any_cast<std::vector<double>>(anyPtr)) {
                checkBounds(doubles->size());
                lastValue = RuntimeValue((*doubles)[idx]);
                return;
            }
            if (auto* values = std::any_cast<std::vector<RuntimeValue>>(anyPtr)) {
                checkBounds(values->size());
                lastValue = (*values)[idx];
                return;
            }
            if (auto* bools = std::any_cast<std::vector<bool>>(anyPtr)) {
                checkBounds(bools->size());
                lastValue = RuntimeValue(static_cast<bool>((*bools)[idx]));
                return;
            }
            if (auto* bytes = std::any_cast<std::vector<uint8_t>>(anyPtr)) {
                checkBounds(bytes->size());
                lastValue = RuntimeValue(static_cast<int>((*bytes)[idx]));
                return;
            }
        }
    }

    // Check if this is a map type
    if (arrayValue.type.starts_with("map")) {
        // Extract the std::any containing the map
        if (auto* anyPtr = std::get_if<std::any>(&arrayValue.value)) {
            // Get the key as a string
            std::string key = indexValue.type == "int" ? std::to_string(indexValue.asInt()) : indexValue.asString();

            // A missing key is an error; m.has(key) asks, m.get(key) reads without failing
            std::vector<RuntimeValue> probe{RuntimeValue(key)};
            bool unused = false;
            if (callMapMethod(arrayValue, "has", probe, unused)) {
                if (!lastValue.asBool()) error("Key not found in map: \"" + key + "\"");
                if (auto* stringMap = std::any_cast<std::unordered_map<std::string, std::string>>(anyPtr)) {
                    lastValue = RuntimeValue(stringMap->at(key));
                } else if (auto* intMap = std::any_cast<std::unordered_map<std::string, int>>(anyPtr)) {
                    lastValue = RuntimeValue(intMap->at(key));
                } else {
                    auto* anyMap = std::any_cast<std::unordered_map<std::string, std::any>>(anyPtr);
                    lastValue = anyToRuntimeValue(anyMap->at(key));
                }
                return;
            }
        }
    }

    error("Cannot index type: " + arrayValue.type);
}

void Interpreter::visit(GroupingExpr& expr) {
    expr.expression->accept(*this);
}

void Interpreter::visit(CastExpr& expr) {
    expr.expression->accept(*this); // Evaluate the expression to be cast
    RuntimeValue sourceValue = lastValue; // The value we want to cast

    TokenType targetType = expr.typeToken.type; // The type we want to cast to

    try {
        switch (targetType) {
            case TokenType::INT: {
                if (sourceValue.type == "int") {
                    lastValue = sourceValue; // Already an int
                    lastValue.enumLabel = nullptr; // An enum value as int is its ordinal
                } else if (isWideInt(sourceValue)) {
                    lastValue = RuntimeValue(static_cast<int>(wideIntOf(sourceValue))); // Keeps the low 32 bits
                } else if (sourceValue.type == "double") {
                    lastValue = RuntimeValue(static_cast<int>(sourceValue.asDouble())); // Truncation
                } else if (sourceValue.type == "bool") {
                    lastValue = RuntimeValue(static_cast<int>(sourceValue.asBool())); // true -> 1, false -> 0
                } else if (sourceValue.type == "string") {
                    try {
                        lastValue = RuntimeValue(std::stoi(sourceValue.asString()));
                    } catch (...) {
                        error("Cannot cast string '" + sourceValue.asString() + "' to int.");
                    }
                } else if (sourceValue.type == "char") {
                    lastValue = RuntimeValue(static_cast<int>(sourceValue.asChar()));
                }
                else {
                    error("Cannot cast " + sourceValue.type + " to int.");
                }
                break;
            }
            case TokenType::DOUBLE: {
                if (sourceValue.type == "double") {
                    lastValue = sourceValue; // Already a double
                } else if (sourceValue.type == "int") {
                    lastValue = RuntimeValue(static_cast<double>(sourceValue.asInt())); // Promotion
                } else if (isWideInt(sourceValue)) {
                    lastValue = RuntimeValue(static_cast<double>(exactIntOf(sourceValue)));
                } else if (sourceValue.type == "bool") {
                    lastValue = RuntimeValue(static_cast<double>(sourceValue.asBool())); // true -> 1.0, false -> 0.0
                } else if (sourceValue.type == "string") {
                    try {
                        lastValue = RuntimeValue(std::stod(sourceValue.asString()));
                    } catch (...) {
                        error("Cannot cast string '" + sourceValue.asString() + "' to double.");
                    }
                } else if (sourceValue.type == "char") {
                     lastValue = RuntimeValue(static_cast<double>(sourceValue.asChar()));
                }
                else {
                    error("Cannot cast " + sourceValue.type + " to double.");
                }
                break;
            }
            case TokenType::STRING: {
                lastValue = RuntimeValue(stringify(sourceValue));
                break;
            }
            case TokenType::BOOL: {
                if (sourceValue.type == "bool") {
                    lastValue = sourceValue; // Already a bool
                } else if (sourceValue.type == "int") {
                    lastValue = RuntimeValue(sourceValue.asInt() != 0);
                } else if (sourceValue.type == "double") {
                    lastValue = RuntimeValue(sourceValue.asDouble() != 0.0);
                } else if (sourceValue.type == "string") {
                    lastValue = RuntimeValue(!sourceValue.asString().empty()); // Non-empty string is true
                }
                else {
                    error("Cannot cast " + sourceValue.type + " to bool.");
                }
                break;
            }
            case TokenType::CHAR: {
                if (sourceValue.type == "char") {
                    lastValue = sourceValue; // Already a char
                } else if (sourceValue.type == "int") {
                    lastValue = RuntimeValue(static_cast<char>(sourceValue.asInt()));
                } else if (sourceValue.type == "string") {
                    if (sourceValue.asString().length() == 1) {
                        lastValue = RuntimeValue(sourceValue.asString()[0]);
                    } else {
                        error("Cannot cast string of length != 1 to char.");
                    }
                }
                else {
                    error("Cannot cast " + sourceValue.type + " to char.");
                }
                break;
            }
            // Add other types as needed
            default: {
                const std::string& target = expr.typeToken.lexeme;
                if (target == "float" || target == "f32" || target == "f64") {
                    // `float` is the documented spelling of the floating-point type; same runtime type as double
                    if (sourceValue.type == "double") lastValue = sourceValue;
                    else if (sourceValue.type == "int") lastValue = RuntimeValue(static_cast<double>(sourceValue.asInt()));
                    else if (isWideInt(sourceValue)) lastValue = RuntimeValue(static_cast<double>(exactIntOf(sourceValue)));
                    else if (sourceValue.type == "bool") lastValue = RuntimeValue(sourceValue.asBool() ? 1.0 : 0.0);
                    else if (sourceValue.type == "char") lastValue = RuntimeValue(static_cast<double>(sourceValue.asChar()));
                    else if (sourceValue.type == "string") {
                        try {
                            lastValue = RuntimeValue(std::stod(sourceValue.asString()));
                        } catch (...) {
                            error("Cannot cast string '" + sourceValue.asString() + "' to " + target + ".");
                        }
                    } else {
                        error("Cannot cast " + sourceValue.type + " to " + target + ".");
                    }
                } else if (target == "i8" || target == "i16" || target == "i32" || target == "i64" ||
                           target == "u8" || target == "u16" || target == "u32" || target == "u64" ||
                           target == "usize" || target == "isize") {
                    // A sized integer: the value must be in the type's range (`as?` gives
                    // None when it is not). A double loses its fraction first.
                    if (std::holds_alternative<int>(sourceValue.value) || isWideInt(sourceValue)) {
                        lastValue = sourceValue;
                        lastValue.enumLabel = nullptr;
                    } else if (sourceValue.type == "double") {
                        double whole = std::trunc(sourceValue.asDouble());
                        if (!(whole >= -9223372036854775808.0 && whole < 18446744073709551616.0)) {
                            error("Value " + formatDouble(sourceValue.asDouble()) + " does not fit in " + target);
                        }
                        lastValue = whole < 0 ? makeInteger(static_cast<long long>(whole))
                                              : makeExactInteger(static_cast<Int128>(static_cast<unsigned long long>(whole)));
                    }
                    else if (sourceValue.type == "bool") lastValue = RuntimeValue(static_cast<int>(sourceValue.asBool()));
                    else if (sourceValue.type == "char") lastValue = RuntimeValue(static_cast<int>(static_cast<unsigned char>(sourceValue.asChar())));
                    else if (sourceValue.type == "string") {
                        const std::string text = sourceValue.asString();
                        bool digits = !text.empty() && text.find_first_not_of("0123456789", text[0] == '-' ? 1 : 0) == std::string::npos &&
                                      text != "-";
                        if (!digits) error("Cannot cast string '" + text + "' to " + target + ".");
                        try {
                            lastValue = text[0] == '-' ? makeInteger(std::stoll(text))
                                                       : makeExactInteger(static_cast<Int128>(std::stoull(text)));
                        } catch (const std::out_of_range&) {
                            error("Value " + text + " does not fit in " + target);
                        }
                    }
                    else error("Cannot cast " + sourceValue.type + " to " + target + ".");
                    checkIntegerRange(exactToString(exactIntOf(lastValue)), lastValue, target, "");
                } else if (target == "any") {
                    lastValue = sourceValue;
                } else if (classes.count(target) || currentEnv->find(target)) {
                    // A class, struct, interface or enum: the value must already be one
                    if (!valueIsType(sourceValue, target)) {
                        error("Cannot cast " + (sourceValue.type == "object" ? sourceValue.asObject()->className
                                                                               : sourceValue.type) + " to " + target + ".");
                    }
                    lastValue = sourceValue;
                } else {
                    error("Unsupported target type for cast: " + expr.typeToken.lexeme);
                }
                break;
            }
        }
        // `value as? T` is an Optional: Some(converted) here, None when the cast fails
        if (expr.isSafe) lastValue = makeOptional(true, lastValue);
    } catch (const std::runtime_error&) {
        if (expr.isSafe) {
            lastValue = RuntimeValue(std::any(), "void");
        } else {
            // Re-throw if not a safe cast
            throw;
        }
    }
}

// Unwraps a RuntimeValue for storage in a map<string, any>.
static std::any runtimeValueToAny(const RuntimeValue& v) {
    if (std::holds_alternative<int>(v.value)) return std::get<int>(v.value);
    if (std::holds_alternative<double>(v.value)) return std::get<double>(v.value);
    if (std::holds_alternative<std::string>(v.value)) return std::get<std::string>(v.value);
    if (std::holds_alternative<char>(v.value)) return std::get<char>(v.value);
    if (std::holds_alternative<bool>(v.value)) return std::get<bool>(v.value);
    if (std::holds_alternative<std::shared_ptr<ClassInstance>>(v.value)) return std::get<std::shared_ptr<ClassInstance>>(v.value);
    if (std::holds_alternative<std::any>(v.value)) return std::get<std::any>(v.value);
    return std::any();
}

void Interpreter::visit(MapLiteralExpr& expr) {
    std::unordered_map<std::string, std::any> mapData;
    for (const auto& pair : expr.entries) {
        pair.second->accept(*this);

        std::any anyValue = runtimeValueToAny(lastValue);

        mapData[pair.first] = anyValue;
    }
    // {1: "one"} keeps its keys as text; the type says they are integers
    lastValue = RuntimeValue(std::any(mapData), expr.intKeys && !mapData.empty() ? "map<int,any>" : "map<string,any>");
}

void Interpreter::visit(ArrayLiteralExpr& expr) {
    // Each element is evaluated once, in order
    std::vector<RuntimeValue> values;
    values.reserve(expr.elements.size());
    for (const auto& element : expr.elements) {
        element->accept(*this);
        values.push_back(lastValue);
    }
    bool uniform = true;
    for (const auto& value : values) uniform = uniform && value.type == values[0].type;

    if (values.empty()) {
        lastValue = RuntimeValue(std::any(values), "array<any>");
    } else if (uniform && values[0].type != "int" && values[0].type != "double" &&
               values[0].type != "string" && values[0].type != "bool") {
        // Objects, arrays, maps, functions: kept as values, typed by their element
        lastValue = RuntimeValue(std::any(values), "array<" + values[0].type + ">");
    } else {
        // int, double, string and bool arrays are stored packed; ints and doubles mix as
        // doubles, and any other mix is an array<any>
        lastValue = makeArray(values, "array<any>");
    }
}

void Interpreter::visit(LambdaExpr& expr) {
    auto closure = std::make_shared<Closure>();
    closure->params = expr.params;
    closure->body = expr.body.get();
    closure->env = currentEnv;
    
    lastValue = RuntimeValue(std::any(closure), "function");
}

void Interpreter::visit(StructInitExpr& expr) {
    std::string structName = expr.name.lexeme;

    // Check if struct is defined
    if (!classes.count(structName)) {
        error("Undefined struct: " + structName);
        return;
    }
    
    // Create new instance
    auto instance = std::make_shared<ClassInstance>();
    instance->className = structName;
    
    // Evaluate and assign fields
    for (const auto& field : expr.fields) {
        std::string fieldName = field.first;
        
        // Evaluate field value
        field.second->accept(*this);
        
        // Assign to instance
        instance->fields[fieldName] = lastValue;
    }
    
    // Return the instance
    lastValue = RuntimeValue(instance);
    // Return the instance
    lastValue = RuntimeValue(instance);
}

// The elements of an array value, whatever its storage (typed vectors for int, double,
// string and bool arrays; RuntimeValue or std::any vectors for everything else).
bool Interpreter::arrayElements(const RuntimeValue& value, std::vector<RuntimeValue>& out) {
    auto* anyPtr = std::get_if<std::any>(&value.value);
    if (!anyPtr) return false;
    if (auto* ints = std::any_cast<std::vector<int>>(anyPtr)) {
        out.reserve(ints->size());
        for (int x : *ints) out.emplace_back(x);
        return true;
    }
    if (auto* strs = std::any_cast<std::vector<std::string>>(anyPtr)) {
        out.reserve(strs->size());
        for (const auto& x : *strs) out.emplace_back(x);
        return true;
    }
    if (auto* dbls = std::any_cast<std::vector<double>>(anyPtr)) {
        out.reserve(dbls->size());
        for (double x : *dbls) out.emplace_back(x);
        return true;
    }
    if (auto* bools = std::any_cast<std::vector<bool>>(anyPtr)) {
        out.reserve(bools->size());
        for (bool x : *bools) out.emplace_back(x);
        return true;
    }
    if (auto* vals = std::any_cast<std::vector<RuntimeValue>>(anyPtr)) {
        out = *vals;
        return true;
    }
    if (auto* anys = std::any_cast<std::vector<std::any>>(anyPtr)) {
        out.reserve(anys->size());
        for (const auto& x : *anys) out.push_back(anyToRuntimeValue(x));
        return true;
    }
    if (auto* objs = std::any_cast<std::vector<std::shared_ptr<ClassInstance>>>(anyPtr)) {
        out.reserve(objs->size());
        for (const auto& x : *objs) out.emplace_back(x);
        return true;
    }
    if (auto* bytes = std::any_cast<std::vector<uint8_t>>(anyPtr)) {
        out.reserve(bytes->size());
        for (uint8_t x : *bytes) out.emplace_back(static_cast<int>(x));
        return true;
    }
    return false;
}

// Number of elements of an array value, or -1 if `value` is not an array.
int Interpreter::arraySize(const RuntimeValue& value) {
    auto* anyPtr = std::get_if<std::any>(&value.value);
    if (!anyPtr) return -1;
    if (auto* v = std::any_cast<std::vector<int>>(anyPtr)) return static_cast<int>(v->size());
    if (auto* v = std::any_cast<std::vector<std::string>>(anyPtr)) return static_cast<int>(v->size());
    if (auto* v = std::any_cast<std::vector<double>>(anyPtr)) return static_cast<int>(v->size());
    if (auto* v = std::any_cast<std::vector<bool>>(anyPtr)) return static_cast<int>(v->size());
    if (auto* v = std::any_cast<std::vector<RuntimeValue>>(anyPtr)) return static_cast<int>(v->size());
    if (auto* v = std::any_cast<std::vector<std::any>>(anyPtr)) return static_cast<int>(v->size());
    if (auto* v = std::any_cast<std::vector<std::shared_ptr<ClassInstance>>>(anyPtr)) return static_cast<int>(v->size());
    if (auto* v = std::any_cast<std::vector<uint8_t>>(anyPtr)) return static_cast<int>(v->size());
    return -1;
}

// Builds an array value from elements. Arrays of int, double, string or bool use typed
// storage (what the natives expect); anything else is stored as RuntimeValues. For an
// empty array the element type comes from `typeHint` ("array<int>", "Array<string>", ...).
RuntimeValue Interpreter::makeArray(const std::vector<RuntimeValue>& elements, const std::string& typeHint) {
    std::string elementType;
    if (!elements.empty()) {
        elementType = elements[0].type;
        for (const auto& e : elements) {
            // Enum values are kept whole (a packed int array would forget their names)
            if (e.enumLabel) {
                elementType = "any";
                break;
            }
            if (e.type == elementType) continue;
            // int and double mix as double
            if ((e.type == "int" || e.type == "double") && (elementType == "int" || elementType == "double")) {
                elementType = "double";
            } else {
                elementType = "any";
                break;
            }
        }
    } else {
        size_t open = typeHint.find('<');
        size_t close = typeHint.rfind('>');
        if (open != std::string::npos && close != std::string::npos && close > open) {
            elementType = typeHint.substr(open + 1, close - open - 1);
        }
        if (elementType == "float" || elementType == "f32" || elementType == "f64") elementType = "double";
    }

    if (elementType == "int") {
        std::vector<int> data;
        data.reserve(elements.size());
        for (const auto& e : elements) data.push_back(std::get<int>(e.value));
        return RuntimeValue(std::any(data), "array<int>");
    }
    if (elementType == "double") {
        std::vector<double> data;
        data.reserve(elements.size());
        for (const auto& e : elements) {
            if (auto* i = std::get_if<int>(&e.value)) data.push_back(*i);
            else data.push_back(std::get<double>(e.value));
        }
        return RuntimeValue(std::any(data), "array<double>");
    }
    if (elementType == "string") {
        std::vector<std::string> data;
        data.reserve(elements.size());
        for (const auto& e : elements) data.push_back(std::get<std::string>(e.value));
        return RuntimeValue(std::any(data), "array<string>");
    }
    if (elementType == "bool") {
        std::vector<bool> data;
        data.reserve(elements.size());
        for (const auto& e : elements) data.push_back(std::get<bool>(e.value));
        return RuntimeValue(std::any(data), "array<bool>");
    }
    return RuntimeValue(std::any(elements), "array<any>");
}

// The entries of a map value, whatever its storage.
bool Interpreter::mapEntries(const RuntimeValue& value, std::vector<std::pair<std::string, RuntimeValue>>& out) {
    auto* anyPtr = std::get_if<std::any>(&value.value);
    if (!anyPtr) return false;
    if (auto* m = std::any_cast<std::unordered_map<std::string, std::any>>(anyPtr)) {
        for (const auto& entry : *m) out.emplace_back(entry.first, anyToRuntimeValue(entry.second));
    } else if (auto* m = std::any_cast<std::unordered_map<std::string, std::string>>(anyPtr)) {
        for (const auto& entry : *m) out.emplace_back(entry.first, RuntimeValue(entry.second));
    } else if (auto* m = std::any_cast<std::unordered_map<std::string, int>>(anyPtr)) {
        for (const auto& entry : *m) out.emplace_back(entry.first, RuntimeValue(entry.second));
    } else {
        return false;
    }
    // unordered_map has no stable order; sort keys so output and iteration are deterministic
    if (hasIntKeys(value)) {
        std::sort(out.begin(), out.end(), [](const auto& a, const auto& b) {
            try { return std::stoll(a.first) < std::stoll(b.first); } catch (...) { return a.first < b.first; }
        });
    } else {
        std::sort(out.begin(), out.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    }
    return true;
}

// Maps store every key as text; a map whose type says `map<int, ...>` shows them as integers.
bool Interpreter::hasIntKeys(const RuntimeValue& map) {
    return map.type.rfind("map<int", 0) == 0 || map.type.rfind("Map<int", 0) == 0;
}

RuntimeValue Interpreter::mapKey(const RuntimeValue& map, const std::string& key) {
    if (hasIntKeys(map)) {
        try { return RuntimeValue(std::stoi(key)); } catch (...) {}
    }
    return RuntimeValue(key);
}

// Field names of a class or struct in declaration order, inherited fields first.
std::vector<std::string> Interpreter::declaredFields(const std::string& className) {
    std::vector<std::string> chain = lineage(className);
    std::vector<std::string> names;
    for (auto it = chain.rbegin(); it != chain.rend(); ++it) {
        const Class& cls = classes[*it];
        if (!cls.methods) continue;
        for (const auto& member : cls.methods->get()) {
            if (auto* field = dynamic_cast<VarDecl*>(member.get())) {
                if (std::find(names.begin(), names.end(), field->name.lexeme) == names.end()) {
                    names.push_back(field->name.lexeme);
                }
            }
        }
    }
    return names;
}

// Values of these classes compare by content; all other class instances by identity.
bool Interpreter::comparesByContent(const std::string& className) {
    if (className.rfind("Optional", 0) == 0 || className == "Result" || className == "io::Result" ||
        className == "Pair") {
        return true;
    }
    if (enumVariants.count(className)) return true;
    auto cls = classes.find(className);
    if (cls != classes.end()) return cls->second.isStruct;
    return className == "Error"; // the built-in Error (a program's own Error class is found above)
}

// The one text form of a value, used by print, println, printf, string interpolation,
// concatenation and `as string`. Strings inside a collection or a payload are quoted.
std::string Interpreter::stringify(const RuntimeValue& v, bool nested, int depth) {
    if (depth > 32) return "...";
    if (auto* s = std::get_if<std::string>(&v.value)) return nested ? "\"" + *s + "\"" : *s;
    if (auto* i = std::get_if<int>(&v.value)) return v.enumLabel ? *v.enumLabel : std::to_string(*i);
    if (auto* d = std::get_if<double>(&v.value)) return formatDouble(*d);
    if (auto* b = std::get_if<bool>(&v.value)) return *b ? "true" : "false";
    if (auto* c = std::get_if<char>(&v.value)) return std::string(1, *c);
    if (std::holds_alternative<std::monostate>(v.value)) {
        return v.type == "module" ? "<module>" : "None";
    }
    if (isWideInt(v)) return exactToString(exactIntOf(v));

    if (auto* o = std::get_if<std::shared_ptr<ClassInstance>>(&v.value)) {
        if (!*o) return "None";
        const std::shared_ptr<ClassInstance> instance = *o;
        const std::string& cls = instance->className;
        auto field = [&](const std::string& name) -> const RuntimeValue* {
            auto it = instance->fields.find(name);
            return it != instance->fields.end() ? &it->second : nullptr;
        };
        auto isTrue = [&](const std::string& name) {
            const RuntimeValue* f = field(name);
            return f && std::holds_alternative<bool>(f->value) && std::get<bool>(f->value);
        };
        // An absent payload (`Ok()`) prints as nothing
        auto payload = [&](const RuntimeValue* f) -> std::string {
            if (!f || std::holds_alternative<std::monostate>(f->value)) return "";
            if (auto* a = std::get_if<std::any>(&f->value); a && !a->has_value()) return "";
            return stringify(*f, true, depth + 1);
        };

        if (cls.rfind("Optional", 0) == 0 && field("hasValue")) {
            return isTrue("hasValue") ? "Some(" + payload(field("value")) + ")" : "None";
        }
        if ((cls == "Result" || cls == "io::Result") && field("isOk")) {
            if (isTrue("isOk")) return "Ok(" + payload(field("value")) + ")";
            if (field("errorValue")) return "Err(" + payload(field("errorValue")) + ")";
            if (const RuntimeValue* err = field("error")) {
                if (auto* errObj = std::get_if<std::shared_ptr<ClassInstance>>(&err->value); errObj && *errObj) {
                    auto message = (*errObj)->fields.find("message");
                    if (message != (*errObj)->fields.end()) return "Err(" + stringify(message->second, true, depth + 1) + ")";
                }
            }
            return "Err()";
        }

        auto variant = enumVariants.find(cls);
        if (variant != enumVariants.end()) {
            std::string out = cls + "(";
            bool first = true;
            for (const auto& name : variant->second.fieldNames) {
                if (!first) out += ", ";
                out += payload(field(name));
                first = false;
            }
            return out + ")";
        }

        // A class that defines toString() prints as its result
        std::string owner;
        if (FunctionDecl* toString = findMethod(cls, "toString", &owner)) {
            bool callable = toString->body != nullptr;
            for (const auto& param : toString->parameters) {
                if (!param.defaultValue && !param.isVariadic) callable = false;
            }
            if (callable) {
                RuntimeValue saved = lastValue;
                RuntimeValue text = callMethod(instance, toString, owner, {});
                lastValue = saved;
                return stringify(text, false, depth + 1);
            }
        }

        // Structs and other instances: Name { field: value, ... } in declaration order
        std::vector<std::string> names = declaredFields(cls);
        std::vector<std::string> extra;
        for (const auto& entry : instance->fields) {
            if (entry.first.rfind("__", 0) == 0) continue;
            if (std::find(names.begin(), names.end(), entry.first) == names.end()) extra.push_back(entry.first);
        }
        std::sort(extra.begin(), extra.end());
        names.insert(names.end(), extra.begin(), extra.end());
        std::string out = cls.empty() ? "{" : cls + " {";
        bool first = true;
        for (const auto& name : names) {
            const RuntimeValue* f = field(name);
            if (!f) continue;
            out += first ? " " : ", ";
            out += name + ": " + stringify(*f, true, depth + 1);
            first = false;
        }
        return out + (first ? "}" : " }");
    }

    if (auto* a = std::get_if<std::any>(&v.value)) {
        if (!a->has_value()) return "None";
        if (v.type == "function") return "<function>";
        std::vector<RuntimeValue> elements;
        if (arrayElements(v, elements)) {
            std::string out = "[";
            for (size_t i = 0; i < elements.size(); ++i) {
                if (i > 0) out += ", ";
                out += stringify(elements[i], true, depth + 1);
            }
            return out + "]";
        }
        std::vector<std::pair<std::string, RuntimeValue>> entries;
        if (mapEntries(v, entries)) {
            std::string out = "{";
            for (size_t i = 0; i < entries.size(); ++i) {
                if (i > 0) out += ", ";
                out += stringify(mapKey(v, entries[i].first), true, depth + 1) + ": " +
                       stringify(entries[i].second, true, depth + 1);
            }
            return out + "}";
        }
        // A scalar or object stored untyped (type "any")
        RuntimeValue unwrapped = anyToRuntimeValue(*a);
        if (!std::holds_alternative<std::any>(unwrapped.value)) return stringify(unwrapped, nested, depth + 1);
    }
    return "[" + v.type + "]";
}

// `==`: numbers, strings, chars and bools by value; arrays, maps, structs, enum values
// with a payload, Optional and Result by content; class instances by identity.
bool Interpreter::valuesEqual(const RuntimeValue& a, const RuntimeValue& b, int depth) {
    if (depth > 64) return false;
    if (isWideInt(a) || isWideInt(b)) {
        // A wide integer never equals an int (it would be an int if it fitted)
        return isWideInt(a) && isWideInt(b) && exactIntOf(a) == exactIntOf(b);
    }
    if (auto* ai = std::get_if<int>(&a.value)) {
        if (auto* bi = std::get_if<int>(&b.value)) return *ai == *bi;
        if (auto* bd = std::get_if<double>(&b.value)) return static_cast<double>(*ai) == *bd;
        return false;
    }
    if (auto* ad = std::get_if<double>(&a.value)) {
        if (auto* bd = std::get_if<double>(&b.value)) return *ad == *bd;
        if (auto* bi = std::get_if<int>(&b.value)) return *ad == static_cast<double>(*bi);
        return false;
    }
    if (auto* as = std::get_if<std::string>(&a.value)) {
        if (auto* bs = std::get_if<std::string>(&b.value)) return *as == *bs;
        if (auto* bc = std::get_if<char>(&b.value)) return as->size() == 1 && (*as)[0] == *bc;
        return false;
    }
    if (auto* ac = std::get_if<char>(&a.value)) {
        if (auto* bc = std::get_if<char>(&b.value)) return *ac == *bc;
        if (auto* bs = std::get_if<std::string>(&b.value)) return bs->size() == 1 && (*bs)[0] == *ac;
        return false;
    }
    if (auto* ab = std::get_if<bool>(&a.value)) {
        if (auto* bb = std::get_if<bool>(&b.value)) return *ab == *bb;
        return false;
    }
    // None equals None, whether written as the literal or held as an empty Optional
    if (a.type == "void" || b.type == "void") {
        if (a.type == "module" || b.type == "module") return false;
        return isNoneValue(a) && isNoneValue(b);
    }
    if (auto* ao = std::get_if<std::shared_ptr<ClassInstance>>(&a.value)) {
        auto* bo = std::get_if<std::shared_ptr<ClassInstance>>(&b.value);
        if (!bo) return false;
        if (*ao == *bo) return true;
        if (!*ao || !*bo) return false;
        if ((*ao)->className != (*bo)->className || !comparesByContent((*ao)->className)) return false;
        const auto& fa = (*ao)->fields;
        const auto& fb = (*bo)->fields;
        if (fa.size() != fb.size()) return false;
        for (const auto& entry : fa) {
            auto other = fb.find(entry.first);
            if (other == fb.end() || !valuesEqual(entry.second, other->second, depth + 1)) return false;
        }
        return true;
    }
    if (auto* aa = std::get_if<std::any>(&a.value)) {
        auto* ba = std::get_if<std::any>(&b.value);
        if (!ba) return false;
        if (!aa->has_value() || !ba->has_value()) return aa->has_value() == ba->has_value();
        std::vector<RuntimeValue> ea, eb;
        if (arrayElements(a, ea)) {
            if (!arrayElements(b, eb) || ea.size() != eb.size()) return false;
            for (size_t i = 0; i < ea.size(); ++i) {
                if (!valuesEqual(ea[i], eb[i], depth + 1)) return false;
            }
            return true;
        }
        std::vector<std::pair<std::string, RuntimeValue>> ma, mb;
        if (mapEntries(a, ma)) {
            if (!mapEntries(b, mb) || ma.size() != mb.size()) return false;
            for (size_t i = 0; i < ma.size(); ++i) {
                if (ma[i].first != mb[i].first || !valuesEqual(ma[i].second, mb[i].second, depth + 1)) return false;
            }
            return true;
        }
        if (auto* ca = std::any_cast<std::shared_ptr<Closure>>(aa)) {
            auto* cb = std::any_cast<std::shared_ptr<Closure>>(ba);
            return cb && *ca == *cb;
        }
        // Scalars and objects stored untyped (type "any")
        RuntimeValue ua = anyToRuntimeValue(*aa);
        RuntimeValue ub = anyToRuntimeValue(*ba);
        if (!std::holds_alternative<std::any>(ua.value) && !std::holds_alternative<std::any>(ub.value)) {
            return valuesEqual(ua, ub, depth + 1);
        }
    }
    return false;
}

// A class followed by its ancestors, nearest first: its superclass chain, then the
// interfaces it and its ancestors name (`class C : Base, P, Q`).
std::vector<std::string> Interpreter::lineage(const std::string& className) {
    std::vector<std::string> order;
    std::vector<std::string> pending{className};
    for (size_t i = 0; i < pending.size() && order.size() < 128; ++i) {
        auto cls = classes.find(pending[i]);
        if (cls == classes.end() || std::find(order.begin(), order.end(), pending[i]) != order.end()) continue;
        order.push_back(pending[i]);
        // Depth-first along the first parent keeps the superclass chain ahead of interfaces
        pending.insert(pending.begin() + i + 1, cls->second.parentNames.begin(), cls->second.parentNames.end());
    }
    return order;
}

// Finds `methodName` in a class or the nearest ancestor that defines it (with a body).
FunctionDecl* Interpreter::findMethod(const std::string& className, const std::string& methodName,
                                      std::string* owner) {
    for (const auto& current : lineage(className)) {
        const Class& cls = classes[current];
        if (!cls.methods) continue;
        for (const auto& member : cls.methods->get()) {
            auto* funcDecl = dynamic_cast<FunctionDecl*>(member.get());
            if (funcDecl && funcDecl->body && funcDecl->name.lexeme == methodName) {
                if (owner) *owner = current;
                return funcDecl;
            }
        }
    }
    return nullptr;
}

// Runs a method (or constructor) body with `this` bound to `instance`. `ownerClass` is
// the class that declares the method, which is where `super` starts looking from.
// True if the statement, or one nested in its blocks, is a `super(...)` call
static bool hasSuperCall(Stmt* stmt) {
    if (!stmt) return false;
    if (auto* expression = dynamic_cast<ExpressionStmt*>(stmt)) {
        auto* call = dynamic_cast<CallExpr*>(expression->expression.get());
        auto* callee = call ? dynamic_cast<VariableExpr*>(call->callee.get()) : nullptr;
        return callee && callee->name.type == TokenType::SUPER;
    }
    if (auto* block = dynamic_cast<BlockStmt*>(stmt)) {
        for (const auto& inner : block->statements) {
            if (hasSuperCall(inner.get())) return true;
        }
        return false;
    }
    if (auto* branch = dynamic_cast<IfStmt*>(stmt)) {
        return hasSuperCall(branch->thenBranch.get()) || hasSuperCall(branch->elseBranch.get());
    }
    if (auto* attempt = dynamic_cast<TryStmt*>(stmt)) {
        if (hasSuperCall(attempt->tryBlock.get()) || hasSuperCall(attempt->finallyBlock.get())) return true;
        for (const auto& clause : attempt->catches) {
            if (hasSuperCall(clause.block.get())) return true;
        }
    }
    return false;
}

bool Interpreter::callsSuperConstructor(FunctionDecl* constructor) {
    auto known = superCallingConstructors.find(constructor);
    if (known != superCallingConstructors.end()) return known->second;
    bool calls = false;
    if (constructor->body) {
        for (const auto& stmt : *constructor->body) calls = calls || hasSuperCall(stmt.get());
    }
    superCallingConstructors[constructor] = calls;
    return calls;
}

RuntimeValue Interpreter::callMethod(const std::shared_ptr<ClassInstance>& instance, FunctionDecl* method,
                                     const std::string& ownerClass, const std::vector<RuntimeValue>& args) {
    if (method->isAsync && method->body) {
        if (!asyncDirect) {
            std::vector<RuntimeValue> kept = args;
            kept.push_back(RuntimeValue(instance));
            return spawnTask([this, instance, method, ownerClass, args]() {
                asyncDirect = true;
                return callMethod(instance, method, ownerClass, args);
            }, kept);
        }
        asyncDirect = false;
    }
    FrameGuard stackFrame(ownerClass + "." + method->name.lexeme, &method->name.file);
    std::string previousModule = currentExecutingModule;
    auto cls = classes.find(ownerClass);
    if (cls != classes.end()) currentExecutingModule = cls->second.moduleName;

    auto previousEnv = currentEnv;
    enterScope();
    currentEnv->define("this", RuntimeValue(instance));
    currentEnv->define("__class", RuntimeValue(ownerClass));

    std::vector<const Parameter*> parameters;
    for (const auto& param : method->parameters) parameters.push_back(&param);

    RuntimeValue result;
    size_t deferBase = deferredStatements.size();
    auto frameEnv = currentEnv;
    try {
        bindParameters(parameters, args,
                       (method->name.lexeme == "constructor" ? "constructor of " + ownerClass
                                                             : "method " + ownerClass + "." + method->name.lexeme));
        // A constructor that does not call super(...) itself: the parent's constructor runs
        // first when it can be called without arguments
        if (method->name.lexeme == "constructor" && cls != classes.end() && !cls->second.superclassName.empty() &&
            !callsSuperConstructor(method)) {
            std::string parentOwner;
            FunctionDecl* parentConstructor = findMethod(cls->second.superclassName, "constructor", &parentOwner);
            bool needsArguments = false;
            if (parentConstructor) {
                for (const auto& param : parentConstructor->parameters) {
                    needsArguments = needsArguments || (!param.defaultValue && !param.isVariadic);
                }
            }
            if (parentConstructor && parentConstructor != method && !needsArguments) {
                callMethod(instance, parentConstructor, parentOwner, {});
            }
        }
        try {
            bool returned = false;
            if (method->body) {
                for (const auto& stmt : *method->body) {
                    if (stmt && runReturning(stmt.get(), result)) { returned = true; break; }
                }
            }
            if (!returned) result = RuntimeValue(std::any(), "void");
        } catch (ReturnException& ret) {
            result = ret.value;
        }
        runDeferred(deferBase, frameEnv);
    } catch (...) {
        currentEnv = previousEnv;
        currentExecutingModule = previousModule;
        throw;
    }

    currentEnv = previousEnv;
    currentExecutingModule = previousModule;
    return result;
}

// Binds call arguments to parameters in the current scope: positional arguments first,
// then named ones (`f(a: 1)`), then defaults; a variadic last parameter takes the rest.
void Interpreter::bindParameters(const std::vector<const Parameter*>& parameters,
                                 const std::vector<RuntimeValue>& args, const std::string& what) {
    std::vector<std::pair<std::string, RuntimeValue>> named;
    named.swap(pendingNamedArgs);

    bool variadic = !parameters.empty() && parameters.back()->isVariadic;
    size_t fixed = variadic ? parameters.size() - 1 : parameters.size();
    if (!variadic && args.size() > fixed) {
        error("Too many arguments for " + what + ": expected " + std::to_string(fixed) +
              ", got " + std::to_string(args.size()));
    }

    std::vector<bool> bound(parameters.size(), false);
    for (size_t i = 0; i < fixed && i < args.size(); ++i) {
        currentEnv->define(parameters[i]->name.lexeme, args[i]);
        bound[i] = true;
    }
    for (auto& entry : named) {
        size_t index = parameters.size();
        for (size_t i = 0; i < fixed; ++i) {
            if (parameters[i]->name.lexeme == entry.first) index = i;
        }
        if (index == parameters.size()) error("Unknown argument name '" + entry.first + "' for " + what);
        if (bound[index]) error("Argument '" + entry.first + "' given more than once for " + what);
        currentEnv->define(entry.first, entry.second);
        bound[index] = true;
    }
    for (size_t i = 0; i < fixed; ++i) {
        if (bound[i]) continue;
        if (!parameters[i]->defaultValue) {
            error("Missing argument for parameter '" + parameters[i]->name.lexeme + "' of " + what);
        }
        parameters[i]->defaultValue->accept(*this);
        currentEnv->define(parameters[i]->name.lexeme, lastValue);
    }
    if (variadic) {
        std::vector<RuntimeValue> rest;
        for (size_t j = fixed; j < args.size(); ++j) rest.push_back(args[j]);
        currentEnv->define(parameters.back()->name.lexeme, makeArray(rest, "array<" + parameters.back()->type + ">"));
    }
}

// One `when` case condition against the subject:
//   value           equality with the subject (or truthiness when there is no subject)
//   in low..high    low <= subject <= high (both ends included), or membership in an array
//   is Type         runtime type test
RuntimeValue Interpreter::makeOptional(bool hasValue, const RuntimeValue& value) {
    auto optional = std::make_shared<ClassInstance>();
    optional->className = "Optional";
    optional->fields["hasValue"] = RuntimeValue(hasValue);
    optional->fields["value"] = hasValue ? value : RuntimeValue(std::any(), "any");
    return RuntimeValue(optional);
}

// Ok(v) / Err(e). An Err keeps the value it was given in "errorValue" (what an Err(e)
// pattern binds) and also exposes it as an Error object in "error", so result.error.message
// works whether the payload was a string or an Error.
RuntimeValue Interpreter::makeResult(bool isOk, const RuntimeValue& payload) {
    auto result = std::make_shared<ClassInstance>();
    result->className = "Result";
    result->fields["isOk"] = RuntimeValue(isOk);
    result->fields["value"] = isOk ? payload : RuntimeValue(std::any(), "any");
    std::shared_ptr<ClassInstance> errorObj;
    if (!isOk && payload.type == "object" && payload.asObject()->className == "Error") {
        errorObj = payload.asObject();
    } else {
        errorObj = std::make_shared<ClassInstance>();
        errorObj->className = "Error";
        errorObj->fields["message"] = (!isOk && payload.type == "string") ? payload : RuntimeValue(std::string(""));
    }
    result->fields["error"] = RuntimeValue(errorObj);
    if (!isOk) result->fields["errorValue"] = payload;
    return RuntimeValue(result);
}

// None is either the void value (the `None` literal) or an Optional without a value.
bool Interpreter::isNoneValue(const RuntimeValue& value) {
    if (value.type == "void") return true;
    if (value.type != "object") return false;
    auto instance = value.asObject();
    if (!instance || instance->className.rfind("Optional", 0) != 0) return false;
    auto it = instance->fields.find("hasValue");
    return it != instance->fields.end() && it->second.type == "bool" && !it->second.asBool();
}

bool Interpreter::matchPattern(Expr* pattern, const RuntimeValue& subject, bool allowBareName,
                               PatternBindings& bindings, bool& matched) {
    // `None ->` matches the None literal and an empty Optional alike
    if (auto* literal = dynamic_cast<LiteralExpr*>(pattern)) {
        if (literal->type != TokenType::NONE) return false;
        matched = isNoneValue(subject);
        return true;
    }
    // In a guarded case, a name that is not a variable names the subject: `n if n > 3 ->`
    if (auto* name = dynamic_cast<VariableExpr*>(pattern)) {
        if (!allowBareName) return false;
        if (name->name.lexeme != "_") {
            if (currentEnv->find(name->name.lexeme)) return false; // an existing variable: compare by value as usual
            bindings.emplace_back(name->name.lexeme, subject);
        }
        matched = true;
        return true;
    }

    auto* call = dynamic_cast<CallExpr*>(pattern);
    if (!call) return false;

    // What the pattern destructures: the payload values, in declaration order
    std::vector<RuntimeValue> payload;
    bool fits = false;
    std::shared_ptr<ClassInstance> instance = subject.type == "object" ? subject.asObject() : nullptr;
    auto field = [&](const std::string& name) {
        auto it = instance->fields.find(name);
        return it != instance->fields.end() ? it->second : RuntimeValue();
    };

    if (auto* callee = dynamic_cast<VariableExpr*>(call->callee.get())) {
        const std::string& n = callee->name.lexeme;
        if (n != "Some" && n != "Ok" && n != "Err") return false;
        if (functions.count(n)) return false; // user-defined function of that name
        if (instance && n == "Some" && instance->className.rfind("Optional", 0) == 0) {
            fits = field("hasValue").type == "bool" && field("hasValue").asBool();
            payload.push_back(field("value"));
        } else if (n == "Some" && subject.type != "void" && !std::holds_alternative<std::monostate>(subject.value) &&
                   !(instance && (instance->className == "Result" || instance->className == "io::Result"))) {
            // An optional that holds its value directly (`val o: int? = 5`, `xs.find(...)`)
            fits = true;
            payload.push_back(subject);
        } else if (instance && n != "Some" &&
                   (instance->className == "Result" || instance->className == "io::Result")) {
            bool isOk = field("isOk").type == "bool" && field("isOk").asBool();
            fits = (n == "Ok") == isOk;
            if (n == "Ok") payload.push_back(field("value"));
            else payload.push_back(instance->fields.count("errorValue") ? field("errorValue") : field("error"));
        }
    } else if (auto* dot = dynamic_cast<BinaryExpr*>(call->callee.get())) {
        auto* owner = dynamic_cast<VariableExpr*>(dot->left.get());
        auto* variantName = dynamic_cast<VariableExpr*>(dot->right.get());
        if (dot->op.type != TokenType::DOT || !owner || !variantName) return false;
        auto variant = enumVariants.find(owner->name.lexeme + "." + variantName->name.lexeme);
        if (variant == enumVariants.end()) return false;
        if (call->arguments.size() != variant->second.fieldNames.size()) {
            error(variant->first + " has " + std::to_string(variant->second.fieldNames.size()) +
                  " field(s), but the pattern lists " + std::to_string(call->arguments.size()));
        }
        fits = instance && instance->className == variant->first;
        if (fits) for (const auto& fieldName : variant->second.fieldNames) payload.push_back(field(fieldName));
    } else {
        return false;
    }

    matched = false;
    if (!fits) return true;
    if (call->arguments.size() > payload.size()) {
        error("Pattern lists more values than there are to destructure");
    }
    for (size_t i = 0; i < call->arguments.size(); ++i) {
        Expr* arg = call->arguments[i].get();
        if (auto* name = dynamic_cast<VariableExpr*>(arg)) {
            if (name->name.lexeme != "_") bindings.emplace_back(name->name.lexeme, payload[i]);
            continue;
        }
        bool nestedMatched = false;
        if (matchPattern(arg, payload[i], false, bindings, nestedMatched)) {
            if (!nestedMatched) return true;
            continue;
        }
        arg->accept(*this); // a literal or expression the payload must equal
        if (!valuesEqual(payload[i], lastValue)) return true;
    }
    matched = true;
    return true;
}

bool Interpreter::whenConditionMatches(Expr* condExpr, const RuntimeValue& subject, bool hasSubject) {

    if (auto* unary = dynamic_cast<UnaryExpr*>(condExpr)) {
        if (unary->op.type == TokenType::IDENTIFIER && unary->op.lexeme == "is") {
            auto* typeExpr = dynamic_cast<VariableExpr*>(unary->right.get());
            if (!typeExpr || !hasSubject) return false;
            return valueIsType(subject, typeExpr->name.lexeme);
        }
        if (unary->op.type == TokenType::IDENTIFIER && unary->op.lexeme == "in") {
            if (!hasSubject) return false;
            // Range: compare against the bounds without materialising the range
            if (auto* rangeExpr = dynamic_cast<BinaryExpr*>(unary->right.get())) {
                if (rangeExpr->op.type == TokenType::DOT_DOT || rangeExpr->op.type == TokenType::DOT_DOT_EQUAL) {
                    bool inclusive = rangeExpr->op.type == TokenType::DOT_DOT_EQUAL;
                    rangeExpr->left->accept(*this);
                    RuntimeValue low = lastValue;
                    rangeExpr->right->accept(*this);
                    RuntimeValue high = lastValue;
                    auto numeric = [](const RuntimeValue& v, double& out) {
                        if (auto* i = std::get_if<int>(&v.value)) { out = *i; return true; }
                        if (auto* d = std::get_if<double>(&v.value)) { out = *d; return true; }
                        if (auto* c = std::get_if<char>(&v.value)) { out = *c; return true; }
                        return false;
                    };
                    double s, l, h;
                    if (!numeric(subject, s) || !numeric(low, l) || !numeric(high, h)) return false;
                    return s >= l && (inclusive ? s <= h : s < h);
                }
            }
            // Collection membership
            unary->right->accept(*this);
            RuntimeValue collection = lastValue;
            if (auto* anyPtr = std::get_if<std::any>(&collection.value)) {
                if (auto* ints = std::any_cast<std::vector<int>>(anyPtr)) {
                    for (int v : *ints) if (valuesEqual(subject, RuntimeValue(v))) return true;
                } else if (auto* strs = std::any_cast<std::vector<std::string>>(anyPtr)) {
                    for (const auto& v : *strs) if (valuesEqual(subject, RuntimeValue(v))) return true;
                } else if (auto* doubles = std::any_cast<std::vector<double>>(anyPtr)) {
                    for (double v : *doubles) if (valuesEqual(subject, RuntimeValue(v))) return true;
                } else if (auto* values = std::any_cast<std::vector<RuntimeValue>>(anyPtr)) {
                    for (const auto& v : *values) if (valuesEqual(subject, v)) return true;
                }
            }
            return false;
        }
    }

    condExpr->accept(*this);
    RuntimeValue condValue = lastValue;
    if (hasSubject) return valuesEqual(subject, condValue);
    return isTruthy(condValue);
}

void Interpreter::visit(WhenExpr& expr) {
    RuntimeValue subjectValue;
    bool hasSubject = false;

    if (expr.condition) {
        expr.condition->accept(*this);
        subjectValue = lastValue;
        hasSubject = true;
    }

    for (const auto& kase : expr.cases) {
        // Skip else cases during normal iteration (handle at end if no match)
        if (kase.isElse) continue;

        bool matchFound = false;
        PatternBindings bindings;

        // Logical OR between multiple conditions in a single case (value1, value2 -> ...)
        for (const auto& condExpr : kase.conditions) {
            bindings.clear();
            bool matched = false;
            if (hasSubject && matchPattern(condExpr.get(), subjectValue, kase.guard != nullptr, bindings, matched)) {
                matchFound = matched;
            } else {
                matchFound = whenConditionMatches(condExpr.get(), subjectValue, hasSubject);
            }

            if (matchFound) break; // Found a matching condition for this case
        }

        if (matchFound) {
            // Names bound by the pattern are visible in the guard and the body only
            enterScope();
            bool guardFailed = false;
            try {
                for (const auto& [name, value] : bindings) currentEnv->define(name, value);
                if (kase.guard) {
                    kase.guard->accept(*this);
                    guardFailed = !isTruthy(lastValue);
                }
                if (!guardFailed) {
                    if (kase.body) {
                        kase.body->accept(*this);
                    } else {
                        lastValue = RuntimeValue();
                    }
                }
            } catch (...) {
                exitScope();
                throw;
            }
            exitScope();
            if (guardFailed) continue; // try the next case
            return; // Exit after executing the first matching case
        }
    }

    // No match found in regular cases, check for else
    for (const auto& kase : expr.cases) {
        if (kase.isElse) {
            if (kase.body) {
                kase.body->accept(*this);
            } else {
                lastValue = RuntimeValue();
            }
            return;
        }
    }
    
    // No match and no else
    lastValue = RuntimeValue();
}

void Interpreter::visit(InterpolatedStringExpr& expr) {
    std::string result;

    for (auto& part : expr.parts) {
        if (part.isExpression && part.expression) {
            // Evaluate the expression
            part.expression->accept(*this);

            result += stringify(lastValue);
        } else {
            // Literal string part
            result += part.literal;
        }
    }

    lastValue = RuntimeValue(result);
}

void Interpreter::visit(AwaitExpr& expr) {
    // `await future` waits for the task and gives its result (or rethrows what it threw);
    // any other value is its own result
    expr.expression->accept(*this);
    lastValue = awaitTask(lastValue);
}

// --- Statement Visitors ---

// The range of a sized integer type; false for other types
static bool integerRange(const std::string& type, Int128& low, Int128& high) {
    static const std::unordered_map<std::string, std::pair<Int128, Int128>> ranges = {
        {"i8", {-128, 127}}, {"i16", {-32768, 32767}},
        {"i32", {std::numeric_limits<int>::min(), std::numeric_limits<int>::max()}},
        {"int", {std::numeric_limits<int>::min(), std::numeric_limits<int>::max()}},
        {"i64", {kMinI64, kMaxI64}}, {"isize", {kMinI64, kMaxI64}},
        {"u8", {0, 255}}, {"u16", {0, 65535}}, {"u32", {0, 4294967295LL}},
        {"u64", {0, kMaxU64}}, {"usize", {0, kMaxU64}}};
    auto range = ranges.find(type);
    if (range == ranges.end()) return false;
    low = range->second.first;
    high = range->second.second;
    return true;
}

// An error when the integer does not fit the sized integer type
void Interpreter::checkIntegerRange(const std::string& shown, const RuntimeValue& value, const std::string& type,
                                    const std::string& where) {
    Int128 low = 0, high = 0;
    if (!integerRange(type, low, high)) return;
    Int128 number = exactIntOf(value);
    if (number < low || number > high) {
        error("Value " + shown + " does not fit in " + type + " (" + exactToString(low) + ".." +
              exactToString(high) + ")" + where);
    }
}

void Interpreter::visit(VarDecl& stmt) {
    checkDebugBreak(stmt.name.file, stmt.name.line);
    //std::cerr << "[DEBUG] VarDecl: declaring variable '" << stmt.name.lexeme << "'" << std::endl;
    RuntimeValue value;

    if (stmt.initializer) {
       // std::cerr << "[DEBUG] VarDecl: evaluating initializer..." << std::endl;
        stmt.initializer->accept(*this);
        value = lastValue;
        // A sized integer type holds only values in its range (`val b: u8 = 300;` is an error)
        if (std::holds_alternative<int>(value.value) || isWideInt(value)) {
            checkIntegerRange(exactToString(exactIntOf(value)), value, stmt.typeName,
                              ", the declared type of '" + stmt.name.lexeme + "'");
        }
        // `var m: map<int, string> = {};` : the keys are integers
        if ((stmt.typeName.starts_with("map<int") || stmt.typeName.starts_with("Map<int")) &&
            value.type.starts_with("map")) {
            value.type = "map<int,any>";
        }
        // `val e: array<int> = [];` : the empty literal takes the declared element type
        if ((stmt.typeName.starts_with("array<") || stmt.typeName.starts_with("Array<")) &&
            value.type == "array<any>" && arraySize(value) == 0) {
            value = makeArray({}, stmt.typeName);
        }
    } else {
        //std::cerr << "[DEBUG] VarDecl: no initializer, using default" << std::endl;
        // Default initialization
        if (stmt.typeName == "int") {
            value = RuntimeValue(std::any(0), "int");
        } else if (stmt.typeName == "double") {
            value = RuntimeValue(std::any(0.0), "double");
        } else if (stmt.typeName == "string") {
            value = RuntimeValue(std::any(std::string("")), "string");
        } else if (stmt.typeName == "bool") {
            value = RuntimeValue(std::any(false), "bool");
        } else {
            value = RuntimeValue(std::any(), "void");
        }
    }

    currentEnv->define(stmt.name.lexeme, value);
    if (!currentModuleName.empty() && currentEnv == globalEnv) {
        moduleVariables[currentModuleName].insert(stmt.name.lexeme);
    }
  //  std::cerr << "[DEBUG] VarDecl: variable defined successfully" << std::endl;
}

void Interpreter::visit(FunctionDecl& stmt) {
    // Only register functions that have bodies
    // Function declarations without bodies are meant to be native function declarations
    // We register them anyway so they are found during lookup, and CallExpr handles the native dispatch
    /*
    if (!stmt.body) {
        return;  // Skip registration - this is a native function declaration
    }
    */

    // If we're loading a module, register function in module namespace
    if (!currentModuleName.empty()) {
        moduleFunctions[currentModuleName].emplace(stmt.name.lexeme, std::ref(stmt));  // Safe reference

        // Also register in global scope for unqualified access (e.g. Text() instead of gui.Text())
        // Skip internal/native declarations (prefixed with __) to avoid polluting global namespace
        if (stmt.name.lexeme.find("__") != 0) {
            Function func;
            for (const auto& param : stmt.parameters) {
                func.parameters.push_back(&param);
            }
            func.returnType = stmt.returnType;
            func.body = std::ref(stmt.body);
            func.isAsync = stmt.isAsync;
            func.file = &stmt.name.file;
            functions[stmt.name.lexeme] = func;
        }
    } else {
        // Store function for later execution in global scope
        Function func;
        for (const auto& param : stmt.parameters) {
            func.parameters.push_back(&param);
        }
        func.returnType = stmt.returnType;
        func.body = std::ref(stmt.body);  // Safe reference instead of raw pointer
        func.isAsync = stmt.isAsync;
        func.file = &stmt.name.file;

        functions[stmt.name.lexeme] = func;
        programFunctions.insert(stmt.name.lexeme);
    }
}

void Interpreter::visit(ClassDecl& stmt) {
    // Store class definition for later instantiation
    Class cls;
    cls.name = stmt.name.lexeme;
    cls.moduleName = currentModuleName;  // Track which module this class belongs to
    cls.methods = std::ref(stmt.methods);  // Safe reference instead of raw pointer
    if (stmt.superclass) {
        cls.superclassName = stmt.superclass->name.lexeme;
        cls.parentNames.push_back(cls.superclassName);
    }
    for (const auto& parent : stmt.interfaces) cls.parentNames.push_back(parent.lexeme);
    cls.isStruct = stmt.isStruct;
    classes[stmt.name.lexeme] = cls;
}

// The names of plain enum values; a RuntimeValue points at its own
static std::unordered_set<std::string> enumLabelNames;

void Interpreter::visit(EnumDecl& stmt) {
    // Store enum values in the environment
    // Each enum value is stored as EnumName.VALUE = integer index
    for (size_t i = 0; i < stmt.values.size(); ++i) {
        std::string fullName = stmt.name.lexeme + "." + stmt.values[i].lexeme;
        if (stmt.hasPayload(i)) {
            // Variant with payload, e.g. Custom(r: int, g: int, b: int): constructed by
            // calling Color.Custom(1, 2, 3) (see visit(CallExpr))
            EnumVariant variant;
            variant.enumName = stmt.name.lexeme;
            variant.variantName = stmt.values[i].lexeme;
            variant.ordinal = static_cast<int>(i);
            for (const auto& field : stmt.payloads[i]) variant.fieldNames.push_back(field.name.lexeme);
            enumVariants[fullName] = variant;
            continue;
        }
        // Store the enum value as an integer (its index) that knows its name
        RuntimeValue value(std::any(static_cast<int>(i)), "int");
        value.enumLabel = &*enumLabelNames.insert(fullName).first;
        currentEnv->define(fullName, value);
    }
    // The names by ordinal (none for a variant with a payload, which is an object)
    std::vector<const std::string*> labels;
    for (size_t i = 0; i < stmt.values.size(); ++i) {
        labels.push_back(stmt.hasPayload(i) ? nullptr
                                            : &*enumLabelNames.insert(stmt.name.lexeme + "." + stmt.values[i].lexeme).first);
    }
    enumLabels[stmt.name.lexeme] = labels;
    if (!currentModuleName.empty()) {
        enumLabels[currentModuleName.substr(currentModuleName.rfind('/') + 1) + "." + stmt.name.lexeme] = labels;
    }
}

void Interpreter::visit(TypeAliasDecl& stmt) {
    // Type aliases are purely compile-time constructs
    // At runtime, they don't need any special handling
    // The alias just maps one type name to another
}

void Interpreter::visit(PackageDecl& stmt) {
    // Skip non-main packages if we're not loading a module
    // These will be loaded via UseStmt when needed
    if (currentModuleName.empty() && stmt.name.lexeme != "main") {
        return;
    }

    // Execute package contents
    for (const auto& s : stmt.declarations) {
        if (s) s->accept(*this);
    }
}

void Interpreter::visit(UseStmt& stmt) {
    namespace fs = std::filesystem;
    std::string moduleName = stmt.moduleName.lexeme;

    // Handle "std/xxx" module names: strip "std/" prefix for search paths
    // and register as just "xxx" so gui.Text() syntax works
    std::string searchName = moduleName;
    std::string registerName = moduleName;
    if (moduleName.starts_with("std/")) {
        searchName = moduleName.substr(4); // strip "std/"
        registerName = searchName;
    }
    // Nested paths (`use net.http;` -> "net/http") are bound under their last segment
    {
        size_t lastSlash = registerName.rfind('/');
        if (lastSlash != std::string::npos) registerName = registerName.substr(lastSlash + 1);
    }

    // First, register the module as a module object in the environment
    // This allows module.function() syntax to work
    RuntimeValue moduleValue(std::any(), "module");
    currentEnv->define(registerName, moduleValue);

    // Search paths in priority order
    std::vector<std::string> searchPaths;

    // Add project-root-relative paths if projectRoot is set
    if (!projectRoot.empty()) {
        searchPaths.push_back(projectRoot + "/src/" + searchName);
        searchPaths.push_back(projectRoot + "/deps/" + searchName + "/src");
        searchPaths.push_back(projectRoot + "/deps/" + searchName);
        // Packages kept beside the project (the same places the analyzer looks in)
        for (const std::string up : {"", "/..", "/../.."}) {
            searchPaths.push_back(projectRoot + up + "/external/stratos-" + searchName + "/src");
            searchPaths.push_back(projectRoot + up + "/external/" + searchName + "/src");
        }
        searchPaths.push_back(projectRoot + "/std/" + searchName);
    }

    // STRATOS_STD names the directory that holds the std modules; it comes before the
    // binary-relative and working-directory lookups
    if (const char* stdDir = std::getenv("STRATOS_STD"); stdDir && *stdDir) {
        std::string base(stdDir);
        searchPaths.push_back(base + "/" + searchName);
        searchPaths.push_back(base + "/encoding/" + searchName);
        searchPaths.push_back(base + "/net/" + searchName);
        searchPaths.push_back(base + "/db/" + searchName);
    }

    // Add binary-relative std path
#ifdef __linux__
    {
        char exeBuf[4096];
        ssize_t len = readlink("/proc/self/exe", exeBuf, sizeof(exeBuf) - 1);
        if (len != -1) {
            exeBuf[len] = '\0';
            // <repo>/src/build/stratos beside <repo>/std, or an installed binary:
            // <prefix>/bin/stratos with <prefix>/lib/stratos/std or <prefix>/share/stratos/std
            fs::path binDir = fs::path(exeBuf).parent_path();
            for (const fs::path& stdDir : {binDir.parent_path().parent_path() / "std",
                                           binDir.parent_path() / "lib" / "stratos" / "std",
                                           binDir.parent_path() / "share" / "stratos" / "std"}) {
                std::string base = stdDir.string();
                searchPaths.push_back(base + "/" + searchName);
                searchPaths.push_back(base + "/encoding/" + searchName);
                searchPaths.push_back(base + "/net/" + searchName);
                searchPaths.push_back(base + "/db/" + searchName);
            }
        }
    }
#endif

    // Add relative paths as fallback
    searchPaths.push_back("src/" + searchName);
    searchPaths.push_back("deps/" + searchName + "/src");
    searchPaths.push_back("deps/" + searchName);
    searchPaths.push_back("std/" + searchName);
    searchPaths.push_back("std/encoding/" + searchName);
    searchPaths.push_back("std/net/" + searchName);
    searchPaths.push_back("std/db/" + searchName);
    searchPaths.push_back("../std/" + searchName);
    searchPaths.push_back("../std/encoding/" + searchName);
    searchPaths.push_back("../std/net/" + searchName);
    searchPaths.push_back("../std/db/" + searchName);
    searchPaths.push_back("../../std/" + searchName);
    searchPaths.push_back("../../std/encoding/" + searchName);
    searchPaths.push_back("../../std/net/" + searchName);
    searchPaths.push_back("../../std/db/" + searchName);
    searchPaths.push_back("../../../std/" + searchName);
    searchPaths.push_back("../../../std/encoding/" + searchName);
    searchPaths.push_back("../../../std/net/" + searchName);
    searchPaths.push_back("../../../std/db/" + searchName);

    // Try each search path until we find the module
    for (const auto& modulePath : searchPaths) {
        std::vector<std::string> filesToLoad;

        // Check if it's a directory
        if (fs::exists(modulePath) && fs::is_directory(modulePath)) {
            // Load all .st files in the module directory
            for (const auto& entry : fs::directory_iterator(modulePath)) {
                if (entry.path().extension() == ".st") {
                    filesToLoad.push_back(entry.path().string());
                }
            }
        }
        // Check if init.st exists in this path
        else {
            std::string initFile = modulePath + "/init.st";
            if (fs::exists(initFile)) {
                filesToLoad.push_back(initFile);
            }
        }

        // If we found files to load, process them
        if (!filesToLoad.empty()) {
            // Save and set current module name to track module context
            std::string previousModuleName = currentModuleName;
            currentModuleName = registerName;

            for (const auto& filePath : filesToLoad) {
                std::ifstream file(filePath);
                if (!file.is_open()) continue;

                std::stringstream buffer;
                buffer << file.rdbuf();
                std::string source = buffer.str();

                try {
                    // Lex, parse, and execute the module file
                    Lexer lexer(source, filePath);
                    std::vector<Token> tokens = lexer.scanTokens();

                    Parser parser(tokens);
                    std::vector<std::unique_ptr<Stmt>> statements = parser.parse();

                    // Store the statements first to keep ClassDecl alive
                    moduleStatements.push_back(std::move(statements));

                    // Execute the module statements (this will register classes, functions, etc.)
                    for (const auto& moduleStmt : moduleStatements.back()) {
                        if (moduleStmt) {
                            moduleStmt->accept(*this);
                        }
                    }
                } catch (const std::exception& e) {
                    error("Error loading module '" + moduleName + "' from " + filePath + ": " + e.what());
                }
            }

            // Restore previous module name after loading
            currentModuleName = previousModuleName;
            return; // Module found and loaded
        }
    }

    // If we get here, the module wasn't found in any search path
    // This is okay for native modules (math, log, etc.)
}

// Puts the scope back when a block is left, however it is left (catching and rethrowing
// to do so would start the unwinding again at every block a `return` passes through)
namespace {
struct ScopeRestore {
    std::shared_ptr<Interpreter::Environment>& current;
    std::shared_ptr<Interpreter::Environment> saved;
    ~ScopeRestore() { current = std::move(saved); }
};
}

void Interpreter::visit(BlockStmt& stmt) {
    ScopeRestore restore{currentEnv, currentEnv};
    enterScope();
    for (const auto& s : stmt.statements) {
        if (s) s->accept(*this);
    }
}

// Runs one statement of a function body. A `return` that is reached through blocks and
// if/else only, which is how most functions return, gives its value back here (true)
// instead of being thrown through every frame in between. Any other statement runs as
// usual, and a `return` inside it (in a loop, a `when`, a `try`) is thrown as before.
bool Interpreter::runReturning(Stmt* stmt, RuntimeValue& result) {
    if (auto* returns = dynamic_cast<ReturnStmt*>(stmt)) {
        if (returns->keyword.line > 0) currentLine = returns->keyword.line;
        checkDebugBreak(returns->keyword.file, returns->keyword.line);
        if (returns->value) {
            returns->value->accept(*this);
            result = lastValue;
        } else {
            result = RuntimeValue(std::any(), "void");
        }
        return true;
    }
    if (auto* branch = dynamic_cast<IfStmt*>(stmt)) {
        branch->condition->accept(*this);
        Stmt* chosen = isTruthy(lastValue) ? branch->thenBranch.get() : branch->elseBranch.get();
        return chosen && runReturning(chosen, result);
    }
    if (auto* block = dynamic_cast<BlockStmt*>(stmt)) {
        ScopeRestore restore{currentEnv, currentEnv};
        enterScope();
        for (const auto& inner : block->statements) {
            if (inner && runReturning(inner.get(), result)) return true;
        }
        return false;
    }
    stmt->accept(*this);
    return false;
}

void Interpreter::visit(ExpressionStmt& stmt) {
    // Debug break - use expression position if available
    if (debugEngine_ && debugEngine_->isEnabled()) {
        // ExpressionStmt doesn't have its own token, but the expression might
        // We'll rely on statement-level breaks in other visitors
    }
    stmt.expression->accept(*this);
    // A call of an async function written as a statement (`run();`) is waited for, so
    // its work and its errors are not lost; keep the Future (`val f = run();`) to go on
    if (dynamic_cast<CallExpr*>(stmt.expression.get()) && taskOf(lastValue)) {
        lastValue = awaitTask(lastValue);
    }
}

void Interpreter::visit(PrintStmt& stmt) {
    stmt.expression->accept(*this);
    RuntimeValue value = lastValue;

    std::cout << stringify(value) << std::endl;
}

void Interpreter::visit(IfStmt& stmt) {
   // std::cerr << "[DEBUG] IfStmt: evaluating condition..." << std::endl;
    stmt.condition->accept(*this);
    RuntimeValue condition = lastValue;
   // std::cerr << "[DEBUG] IfStmt: condition type=" << condition.type << std::endl;

    bool truthiness = isTruthy(condition);
  //  std::cerr << "[DEBUG] IfStmt: isTruthy=" << truthiness << std::endl;

    if (truthiness) {
     //   std::cerr << "[DEBUG] IfStmt: executing then branch" << std::endl;
        stmt.thenBranch->accept(*this);
    } else if (stmt.elseBranch) {
     //   std::cerr << "[DEBUG] IfStmt: executing else branch" << std::endl;
        stmt.elseBranch->accept(*this);
    } else {
       // std::cerr << "[DEBUG] IfStmt: no branch executed" << std::endl;
    }
}

void Interpreter::visit(WhileStmt& stmt) {
    while (true) {
        yieldInterpreter();
        stmt.condition->accept(*this);
        RuntimeValue condition = lastValue;

        if (!isTruthy(condition)) break;

        try {
            stmt.body->accept(*this);
        } catch (BreakException&) {
            break;
        } catch (ContinueException&) {
            continue;
        }
    }
}

void Interpreter::visit(ForStmt& stmt) {
    checkDebugBreak(stmt.variable.file, stmt.variable.line);
    // Evaluate the iterable expression
    stmt.iterable->accept(*this);
    RuntimeValue iterableValue = lastValue;

    // Runs the body once with the loop variable bound; false means `break`
    auto savedEnv = currentEnv;
    auto runBody = [&](const RuntimeValue& element) -> bool {
        yieldInterpreter();
        ScopeRestore restore{currentEnv, savedEnv};
        enterScope();
        currentEnv->define(stmt.variable.lexeme, element);
        try {
            stmt.body->accept(*this);
        } catch (BreakException&) {
            return false;
        } catch (ContinueException&) {
            return true;
        }
        return true;
    };

    if (iterableValue.type.starts_with("array") || iterableValue.type.starts_with("List<") ||
        iterableValue.type.starts_with("Set<")) {
        auto* anyPtr = std::get_if<std::any>(&iterableValue.value);
        if (!anyPtr) error("Invalid array value in for loop");
        // Ranges and string arrays are iterated in place; other element types are copied out
        if (auto* ints = std::any_cast<std::vector<int>>(anyPtr)) {
            for (int element : *ints) {
                if (!runBody(RuntimeValue(element))) break;
            }
        } else if (auto* strs = std::any_cast<std::vector<std::string>>(anyPtr)) {
            for (const auto& element : *strs) {
                if (!runBody(RuntimeValue(element))) break;
            }
        } else {
            std::vector<RuntimeValue> elements;
            if (!arrayElements(iterableValue, elements)) {
                error("Unsupported array type in for loop: " + iterableValue.type);
            }
            for (const auto& element : elements) {
                if (!runBody(element)) break;
            }
        }
    } else if (iterableValue.type.starts_with("map")) {
        // A map iterates over its keys, in key order
        std::vector<std::pair<std::string, RuntimeValue>> entries;
        if (!mapEntries(iterableValue, entries)) {
            error("Unsupported map type in for loop: " + iterableValue.type);
        }
        for (const auto& entry : entries) {
            if (!runBody(mapKey(iterableValue, entry.first))) break;
        }
    } else if (iterableValue.type == "string" && std::holds_alternative<std::string>(iterableValue.value)) {
        // A string iterates over its characters (code points), each as a one-character string
        const std::string& text = std::get<std::string>(iterableValue.value);
        for (const auto& character : utf8Chars(text)) {
            if (!runBody(RuntimeValue(character))) break;
        }
    } else {
        error("For loop requires an iterable (array, map, or string), got: " + iterableValue.type);
    }
}

void Interpreter::visit(ReturnStmt& stmt) {
    if (stmt.keyword.line > 0) currentLine = stmt.keyword.line;
    checkDebugBreak(stmt.keyword.file, stmt.keyword.line);
    RuntimeValue value;

    if (stmt.value) {
        stmt.value->accept(*this);
        value = lastValue;
    } else {
        value = RuntimeValue(std::any(), "void");
    }

    // Deferred statements run when the enclosing function exits (see runDeferred),
    // whether it leaves through `return` or by reaching the end of its body.
    throw ReturnException(value);
}

void Interpreter::visit(BreakStmt& stmt) {
    throw BreakException();
}

void Interpreter::visit(ContinueStmt& stmt) {
    throw ContinueException();
}

void Interpreter::visit(DeferStmt& stmt) {
    // Store the deferred statement for later execution
    // The deferred statement will be executed when the current function returns
    if (stmt.statement) {
        deferredStatements.push_back({stmt.statement.get(), currentEnv});
    }
}

// Runs the statements deferred since `base` in LIFO order, in the environment of
// the function that registered them.
void Interpreter::runDeferred(size_t base, std::shared_ptr<Environment> frameEnv) {
    while (deferredStatements.size() > base) {
        auto [deferred, scope] = deferredStatements.back();
        deferredStatements.pop_back();
        if (!deferred) continue;
        auto saved = currentEnv;
        RuntimeValue savedLast = lastValue;
        // The scope the defer statement ran in, so it still sees loop variables and
        // block-local names (`for i in 0..2 { defer println(i); }`)
        currentEnv = scope ? scope : frameEnv;
        try {
            deferred->accept(*this);
        } catch (...) {
            currentEnv = saved;
            deferredStatements.resize(base);
            throw;
        }
        currentEnv = saved;
        lastValue = savedLast;
    }
}

// Builds the object bound by `catch (e)` for a runtime error raised by the interpreter.
static RuntimeValue makeErrorObject(std::string message) {
    const std::string prefix = "Runtime error: ";
    while (message.rfind(prefix, 0) == 0) message = message.substr(prefix.size());
    auto errorObj = std::make_shared<ClassInstance>();
    errorObj->className = "Error";
    errorObj->fields["message"] = RuntimeValue(message);
    return RuntimeValue(errorObj);
}

void Interpreter::visit(TryStmt& stmt) {
    auto savedEnv = currentEnv;
    std::string savedModule = currentExecutingModule;
    size_t deferBase = deferredStatements.size();

    auto unwind = [&]() {
        // Leave the scopes entered inside the try block and run what they deferred
        runDeferred(deferBase, savedEnv);
        currentEnv = savedEnv;
        currentExecutingModule = savedModule;
    };
    auto runFinally = [&]() {
        if (stmt.finallyBlock) {
            RuntimeValue savedLast = lastValue;
            stmt.finallyBlock->accept(*this);
            lastValue = savedLast;
        }
    };
    // The first clause whose type accepts the value. `catch (e)`, `catch (e: any)` and
    // `catch (e: Error)` accept everything (every runtime error is an Error; thrown values
    // of other types are caught by them too); `catch (e: T)` accepts a T or a subclass.
    auto matchingClause = [&](const RuntimeValue& caught) -> CatchClause* {
        for (auto& clause : stmt.catches) {
            const std::string& type = clause.type;
            if (type.empty() || type == "any" || type == "Error" || type == "io.Error" || type == "Exception" ||
                valueIsType(caught, type)) {
                return &clause;
            }
        }
        return nullptr;
    };
    // Returns false if no clause takes the value (the caller rethrows)
    auto runCatch = [&](const RuntimeValue& caught) -> bool {
        CatchClause* clause = matchingClause(caught);
        unwind();
        if (!clause) return false;
        if (!clause->block) return true;
        enterScope();
        if (!clause->variable.lexeme.empty()) {
            currentEnv->define(clause->variable.lexeme, caught);
        }
        try {
            clause->block->accept(*this);
        } catch (...) {
            currentEnv = savedEnv;
            runFinally();
            throw;
        }
        currentEnv = savedEnv;
        return true;
    };

    try {
        stmt.tryBlock->accept(*this);
    } catch (ReturnException&) {
        // Control flow, not an error: run finally and keep unwinding
        currentEnv = savedEnv;
        runFinally();
        throw;
    } catch (BreakException&) {
        currentEnv = savedEnv;
        runFinally();
        throw;
    } catch (ContinueException&) {
        currentEnv = savedEnv;
        runFinally();
        throw;
    } catch (ThrowException& thrown) {
        if (stmt.catches.empty()) { unwind(); runFinally(); throw; }
        RuntimeValue caught = thrown.value;
        if (!runCatch(caught)) { runFinally(); throw; }
        runFinally();
        return;
    } catch (std::exception& e) {
        if (stmt.catches.empty()) { unwind(); runFinally(); throw; }
        if (!runCatch(makeErrorObject(e.what()))) { runFinally(); throw; }
        runFinally();
        return;
    }
    runFinally();
}

void Interpreter::visit(ExpectExpr& expr) {
    auto savedEnv = currentEnv;
    std::string savedModule = currentExecutingModule;
    size_t deferBase = deferredStatements.size();

    bool failed = false;
    RuntimeValue value;
    RuntimeValue failure; // What `else (e)` names: the Err payload, the thrown value, or None
    try {
        expr.expression->accept(*this);
        value = lastValue;
    } catch (ReturnException&) {
        throw;
    } catch (BreakException&) {
        throw;
    } catch (ContinueException&) {
        throw;
    } catch (ThrowException& thrown) {
        // A thrown value or runtime error while evaluating the operand counts as failure
        failure = thrown.value;
        runDeferred(deferBase, savedEnv);
        currentEnv = savedEnv;
        currentExecutingModule = savedModule;
        failed = true;
    } catch (std::exception& e) {
        failure = makeErrorObject(e.what());
        runDeferred(deferBase, savedEnv);
        currentEnv = savedEnv;
        currentExecutingModule = savedModule;
        failed = true;
    }

    if (!failed) {
        if (value.type == "void") {
            failed = true; // None / no value
        } else if (value.type == "object") {
            auto* objPtr = std::get_if<std::shared_ptr<ClassInstance>>(&value.value);
            if (!objPtr || !*objPtr) {
                failed = true;
            } else {
                auto& fields = (*objPtr)->fields;
                auto okIt = fields.find("isOk");
                auto hasIt = fields.find("hasValue");
                if (okIt != fields.end() && okIt->second.type == "bool") {
                    // Result<T, E>
                    if (okIt->second.asBool()) value = fields.count("value") ? fields["value"] : RuntimeValue();
                    else {
                        failed = true;
                        // What an Err(e) pattern binds: the value the Err was given
                        if (fields.count("errorValue")) failure = fields["errorValue"];
                        else if (fields.count("error")) failure = fields["error"];
                    }
                } else if ((*objPtr)->className == "Optional" && hasIt != fields.end() && hasIt->second.type == "bool") {
                    if (hasIt->second.asBool()) value = fields.count("value") ? fields["value"] : RuntimeValue();
                    else failed = true;
                }
            }
        }
    }

    if (failed) {
        // The else block normally leaves the function (return) or loop (break/continue).
        // If it falls through, the expect expression has no value.
        if (expr.elseBlock && !expr.errorName.lexeme.empty()) {
            auto blockEnv = std::make_shared<Environment>();
            blockEnv->parent = currentEnv;
            blockEnv->define(expr.errorName.lexeme, failure);
            auto outerEnv = currentEnv;
            currentEnv = blockEnv;
            try {
                expr.elseBlock->accept(*this);
            } catch (...) {
                currentEnv = outerEnv;
                throw;
            }
            currentEnv = outerEnv;
        } else if (expr.elseBlock) {
            expr.elseBlock->accept(*this);
        }
        lastValue = RuntimeValue();
        return;
    }
    lastValue = value;
}

void Interpreter::visit(IfExpr& expr) {
    // Only the selected branch is evaluated
    expr.condition->accept(*this);
    bool condition = isTruthy(lastValue);
    (condition ? expr.thenBranch : expr.elseBranch)->accept(*this);
}

void Interpreter::visit(ThrowExpr& expr) {
    expr.value->accept(*this);
    if (expr.keyword.line > 0) currentLine = expr.keyword.line;
    ThrowException thrown(lastValue);
    noteErrorSite(thrown.what());
    throw thrown;
}

// The value behind `a ?: b` and `a?.b`: false when `subject` is None; Some(x) stands for x
// `user.name` where user is Some(u): a member of the object inside is read through the
// Optional (the checker only lets this through after a test for None). The members of
// Optional itself are not affected, and None stays None.
void Interpreter::seeThroughOptional(RuntimeValue& receiver, const std::string& member) {
    if (receiver.type != "object") return;
    auto instance = receiver.asObject();
    if (!instance || (instance->className != "Optional" && instance->className.rfind("Optional<", 0) != 0)) return;
    if (member == "isSome" || member == "isNone" || member == "unwrap" || member == "unwrapOr" ||
        member == "hasValue" || member == "value") {
        return;
    }
    auto has = instance->fields.find("hasValue");
    auto inner = instance->fields.find("value");
    if (has == instance->fields.end() || has->second.type != "bool" || !has->second.asBool()) return;
    if (inner == instance->fields.end() || inner->second.type != "object") return;
    receiver = RuntimeValue(inner->second);
}

bool Interpreter::unwrapPresent(RuntimeValue& subject) {
    if (isNoneValue(subject)) return false;
    if (subject.type == "object") {
        auto instance = subject.asObject();
        if (instance && (instance->className == "Optional" || instance->className.rfind("Optional<", 0) == 0)) {
            subject = instance->fields["value"];
        }
    }
    return true;
}

void Interpreter::visit(ElvisExpr& expr) {
    expr.left->accept(*this);
    RuntimeValue subject = lastValue;
    if (unwrapPresent(subject)) {
        lastValue = subject;
    } else {
        expr.right->accept(*this);
    }
}

void Interpreter::visit(SafeNavExpr& expr) {
    expr.subject->accept(*this);
    RuntimeValue subject = lastValue;
    if (unwrapPresent(subject)) {
        expr.access->accept(*this);
        lastValue = executeCallback(lastValue, {subject});
    } else {
        lastValue = RuntimeValue();
    }
}

void Interpreter::visit(SteppedRangeExpr& expr) {
    expr.from->accept(*this);
    RuntimeValue fromValue = lastValue;
    expr.to->accept(*this);
    RuntimeValue toValue = lastValue;
    expr.step->accept(*this);
    RuntimeValue stepValue = lastValue;
    if (fromValue.type != "int" || toValue.type != "int" || stepValue.type != "int") {
        error("A range needs int bounds and an int step");
    }
    long long from = fromValue.asInt(), to = toValue.asInt(), step = stepValue.asInt();
    if (step <= 0) error("The step of a range must be greater than 0, got " + std::to_string(step));
    std::vector<int> values;
    if (expr.descending) {
        for (long long i = from; expr.inclusive ? i >= to : i > to; i -= step) values.push_back(static_cast<int>(i));
    } else {
        for (long long i = from; expr.inclusive ? i <= to : i < to; i += step) values.push_back(static_cast<int>(i));
    }
    lastValue = RuntimeValue(std::any(values), "array<int>");
}

void Interpreter::visit(GoStmt& stmt) {
    stmt.target->accept(*this);
    if (lastValue.type != "function") {
        error("'go' requires a function call or function value");
    }
    // `go f(a, b);` : the call sees its arguments as they are now
    if (auto* thunk = dynamic_cast<LambdaExpr*>(stmt.target.get()); thunk && thunk->spawnsCall) {
        auto closure = std::make_shared<Closure>(
            *std::any_cast<std::shared_ptr<Closure>>(std::get<std::any>(lastValue.value)));
        closure->env = snapshotScope();
        lastValue = RuntimeValue(std::any(closure), "function");
    }
    spawnGoroutine(lastValue);
    lastValue = RuntimeValue();
}

void Interpreter::visit(DestructuringDecl& stmt) {
    // Evaluate the initializer
    stmt.initializer->accept(*this);
    RuntimeValue value = lastValue;

    // Object destructuring: val {name, age} = obj  (binds fields by name)
    if (stmt.isObject) {
        if (value.type == "object") {
            auto instance = value.asObject();
            for (const auto& name : stmt.names) {
                auto it = instance->fields.find(name.lexeme);
                if (it == instance->fields.end()) {
                    error("Cannot destructure: '" + instance->className + "' has no field '" + name.lexeme + "'");
                }
                currentEnv->define(name.lexeme, it->second);
            }
            return;
        }
        if (value.type.starts_with("map")) {
            if (auto* anyPtr = std::get_if<std::any>(&value.value)) {
                if (auto* m = std::any_cast<std::unordered_map<std::string, std::any>>(anyPtr)) {
                    for (const auto& name : stmt.names) {
                        auto it = m->find(name.lexeme);
                        if (it == m->end()) error("Cannot destructure: map has no key '" + name.lexeme + "'");
                        currentEnv->define(name.lexeme, anyToRuntimeValue(it->second));
                    }
                    return;
                }
            }
        }
        error("Cannot destructure fields from type: " + value.type);
    }

    // Handle array destructuring
    if (value.type.starts_with("array")) {
        auto& anyValue = std::get<std::any>(value.value);

        // Handle array<int>
        if (value.type == "array<int>") {
            try {
                auto& vec = std::any_cast<std::vector<int>&>(anyValue);
                for (size_t i = 0; i < stmt.names.size(); ++i) {
                    if (i < vec.size()) {
                        currentEnv->define(stmt.names[i].lexeme, RuntimeValue(vec[i]));
                    } else {
                        currentEnv->define(stmt.names[i].lexeme, RuntimeValue(0));
                    }
                }
            } catch (const std::bad_any_cast&) {
                error("Failed to destructure array<int>");
            }
        }
        // Handle array<string>
        else if (value.type == "array<string>") {
            try {
                auto& vec = std::any_cast<std::vector<std::string>&>(anyValue);
                for (size_t i = 0; i < stmt.names.size(); ++i) {
                    if (i < vec.size()) {
                        currentEnv->define(stmt.names[i].lexeme, RuntimeValue(vec[i]));
                    } else {
                        currentEnv->define(stmt.names[i].lexeme, RuntimeValue(std::string("")));
                    }
                }
            } catch (const std::bad_any_cast&) {
                error("Failed to destructure array<string>");
            }
        }
        // Handle array<any> (generic arrays)
        else if (value.type == "array<any>") {
            try {
                auto& vec = std::any_cast<std::vector<RuntimeValue>&>(anyValue);
                for (size_t i = 0; i < stmt.names.size(); ++i) {
                    if (i < vec.size()) {
                        currentEnv->define(stmt.names[i].lexeme, vec[i]);
                    } else {
                        currentEnv->define(stmt.names[i].lexeme, RuntimeValue());
                    }
                }
            } catch (const std::bad_any_cast&) {
                error("Failed to destructure array<any>");
            }
        }
        else {
            error("Destructuring not supported for type: " + value.type);
        }
    }
    else {
        error("Cannot destructure non-array type: " + value.type);
    }
}

static std::vector<RuntimeValue>& channelQueue(const std::shared_ptr<ClassInstance>& channel);
static bool channelClosed(const std::shared_ptr<ClassInstance>& channel);

void Interpreter::visit(SelectStmt& stmt) {
    // Go-style select: the first case (in source order) whose channel is ready runs.
    // With no ready case, the `else` case runs; without one, select waits for a channel.
    struct Candidate {
        SelectCase* selectCase;
        std::shared_ptr<ClassInstance> channel;
        RuntimeValue sendValue;
    };
    std::vector<Candidate> candidates;
    SelectCase* defaultCase = nullptr;

    // Channels and values to send are evaluated once, in order
    for (auto& selectCase : stmt.cases) {
        if (selectCase.kind == SelectCase::Kind::DEFAULT) {
            defaultCase = &selectCase;
            continue;
        }
        selectCase.channel->accept(*this);
        RuntimeValue channelValue = lastValue;
        // A Timer or Ticker stands for its channel
        if (channelValue.type == "object" && channelValue.asObject() &&
            (channelValue.asObject()->className == "Ticker" || channelValue.asObject()->className == "Timer")) {
            auto held = channelValue.asObject()->fields.find("channel");
            if (held != channelValue.asObject()->fields.end()) channelValue = held->second;
        }
        if (!isChannelValue(channelValue) || !channelValue.asObject()) {
            error("select: a case needs a channel, got " + channelValue.type);
        }
        Candidate candidate{&selectCase, channelValue.asObject(), RuntimeValue()};
        if (selectCase.kind == SelectCase::Kind::SEND) {
            selectCase.sendValue->accept(*this);
            candidate.sendValue = lastValue;
        }
        candidates.push_back(candidate);
    }

    // A send is always possible; a receive when a value waits or the channel is closed
    auto readyCase = [&]() -> Candidate* {
        for (auto& candidate : candidates) {
            if (candidate.selectCase->kind == SelectCase::Kind::SEND) return &candidate;
            if (!channelQueue(candidate.channel).empty() || channelClosed(candidate.channel)) return &candidate;
        }
        return nullptr;
    };

    Candidate* chosen = readyCase();
    if (!chosen && !defaultCase) {
        if (candidates.empty()) return;
        waitUntil([&]() { return readyCase() != nullptr; }, "select");
        chosen = readyCase();
    }
    if (!chosen) {
        if (defaultCase && defaultCase->body) defaultCase->body->accept(*this);
        return;
    }

    if (chosen->selectCase->kind == SelectCase::Kind::SEND) {
        channelSend(chosen->channel, chosen->sendValue);
    } else {
        auto& queue = channelQueue(chosen->channel);
        RuntimeValue received; // None from a closed, empty channel
        if (!queue.empty()) {
            received = queue.front();
            queue.erase(queue.begin());
            interpreterChanged.notify_all();
        }
        if (!chosen->selectCase->variable.lexeme.empty()) {
            currentEnv->define(chosen->selectCase->variable.lexeme, received);
        }
    }
    if (chosen->selectCase->body) chosen->selectCase->body->accept(*this);
}

// --- Helper Methods ---

// A native declared to return an enum gives its ordinal: the value gets the enum's name
RuntimeValue Interpreter::labelEnumResult(const std::string& module, const std::string& function, RuntimeValue value) {
    if (value.enumLabel || !std::holds_alternative<int>(value.value)) return value;
    auto functions = moduleFunctions.find(module);
    if (functions == moduleFunctions.end()) return value;
    auto declared = functions->second.find(function);
    if (declared == functions->second.end()) return value;
    const std::string& returns = declared->second.get().returnType;
    auto labels = enumLabels.find(module + "." + returns);
    if (labels == enumLabels.end()) return value;
    int ordinal = std::get<int>(value.value);
    if (ordinal >= 0 && ordinal < static_cast<int>(labels->second.size())) value.enumLabel = labels->second[ordinal];
    return value;
}

RuntimeValue Interpreter::evaluateNativeCall(const std::string& moduleName,
                                             const std::string& functionName,
                                             const std::vector<RuntimeValue>& args) {
    return labelEnumResult(moduleName, functionName, nativeCall(moduleName, functionName, args));
}

RuntimeValue Interpreter::nativeCall(const std::string& moduleName,
                                     const std::string& functionName,
                                     const std::vector<RuntimeValue>& args) {
    auto& registry = NativeRegistry::getInstance();

    if (!registry.isNative(moduleName, functionName)) {
        error("Native function not found: " + moduleName + "::" + functionName);
    }
    if (!pendingNamedArgs.empty()) {
        pendingNamedArgs.clear();
        error("Named arguments are not supported when calling " + moduleName + "." + functionName + "()");
    }

    // Convert RuntimeValue arguments to std::any for NativeRegistry
    // Extract actual values from variant before converting to std::any
    std::vector<std::any> nativeArgs;
    const bool printsText = moduleName == "prelude" &&
        (functionName == "print" || functionName == "println" || functionName == "printf" || functionName == "panic");
    // std::cout << "Calling native: " << moduleName << "::" << functionName << std::endl;
    for (const auto& arg : args) {
        // std::cout << "  Arg type: " << arg.type << " index: " << arg.value.index() << std::endl;
        std::any anyValue;
        if (printsText) {
            // print/println/printf/panic show every value in its one text form
            anyValue = stringify(arg);
        } else if (std::holds_alternative<int>(arg.value)) {
            anyValue = std::get<int>(arg.value);
        } else if (std::holds_alternative<double>(arg.value)) {
            anyValue = std::get<double>(arg.value);
        } else if (std::holds_alternative<std::string>(arg.value)) {
            // std::cout << "  Arg string value: " << std::get<std::string>(arg.value) << std::endl;
            anyValue = std::get<std::string>(arg.value);
        } else if (std::holds_alternative<char>(arg.value)) {
            anyValue = std::get<char>(arg.value);
        } else if (std::holds_alternative<bool>(arg.value)) {
            anyValue = std::get<bool>(arg.value);
        } else if (std::holds_alternative<std::shared_ptr<ClassInstance>>(arg.value)) {
            anyValue = std::get<std::shared_ptr<ClassInstance>>(arg.value);
        } else if (std::holds_alternative<std::any>(arg.value)) {
            // Handle arrays and maps (stored as std::any)
            anyValue = std::get<std::any>(arg.value);
        }
        // std::monostate (void) remains as empty std::any
        nativeArgs.push_back(anyValue);
    }

    // Call the native function
    auto nativeFunc = registry.getFunction(moduleName, functionName);

    // Natives declared with `double` parameters accept ints (math.sqrt(16))
    if (registry.hasSignature(moduleName, functionName)) {
        auto sig = registry.getSignature(moduleName, functionName);
        for (size_t i = 0; i < nativeArgs.size() && i < sig.paramTypes.size(); ++i) {
            if (sig.paramTypes[i] == "double" && nativeArgs[i].type() == typeid(int)) {
                nativeArgs[i] = static_cast<double>(std::any_cast<int>(nativeArgs[i]));
            }
        }
    }

    // Natives that sleep or wait on the network let other threads interpret meanwhile
    // (they work on copies of their arguments and never touch interpreter state)
    const bool sleeps = ((functionName == "sleep" || functionName == "delay") &&
                         (moduleName == "concurrent" || moduleName == "async" || moduleName == "time")) ||
                        moduleName == "websocket" || moduleName == "redis" || moduleName == "psql" ||
                        moduleName == "mysql";

    // Off the main thread a sleep is taken in slices, so that a task nothing waits for
    // any more stops when the program ends
    if ((functionName == "sleep" || functionName == "delay") && moduleName != "websocket" && sleeps &&
        std::this_thread::get_id() != mainThreadId && !args.empty() && args[0].type == "int") {
        sleepFor(args[0].asInt());
        return RuntimeValue();
    }

    std::any result;
    try {
        if (sleeps) {
            runUnlocked([&]() { result = nativeFunc(nativeArgs); });
        } else {
            result = nativeFunc(nativeArgs);
        }
    } catch (const std::bad_any_cast&) {
        // A native received an argument of a type it does not handle. Report it as an
        // ordinary runtime error instead of letting the process abort.
        error("Type error calling " + moduleName + "." + functionName + "(): argument types do not match what the function accepts");
    } catch (const std::out_of_range&) {
        error("Wrong number of arguments calling " + moduleName + "." + functionName + "()");
    }

    // Convert result back to RuntimeValue
    // Use FunctionSignature if available, otherwise infer from module
    std::string resultType = "void";

    if (registry.hasSignature(moduleName, functionName)) {
        // Use the registered signature's return type
        auto signature = registry.getSignature(moduleName, functionName);
        resultType = signature.returnType;

        // Handle object types (they are ClassInstance)
        if (resultType.starts_with("Result") || resultType == "Channel" ||
            resultType == "WaitGroup" || resultType == "Mutex" ||
            resultType == "Optional" || resultType == "File" ||
            resultType == "WorkerPool" || resultType == "Router" ||
            resultType == "Server" || resultType == "Request" ||
            resultType == "Response" || resultType == "JsonValue" ||
            resultType == "Time" || resultType == "Duration") {
            resultType = "object";
        }
    } else {
        // Look up the declared return type from the FunctionDecl in moduleFunctions.
        // This uses the return type written in the .st file (e.g. `fn __gui_text_create(...) int;`)
        // so new modules work automatically without hardcoding.
        bool foundDecl = false;
        if (moduleFunctions.count(moduleName) &&
            moduleFunctions.at(moduleName).count(functionName)) {
            const FunctionDecl& decl = moduleFunctions.at(moduleName).at(functionName).get();
            if (!decl.returnType.empty()) {
                resultType = decl.returnType;
                foundDecl = true;
            }
        }

        if (!foundDecl) {
            // Last resort: infer type from the actual std::any result
            if (result.has_value()) {
                if (result.type() == typeid(int)) resultType = "int";
                else if (result.type() == typeid(double)) resultType = "double";
                else if (result.type() == typeid(std::string)) resultType = "string";
                else if (result.type() == typeid(bool)) resultType = "bool";
                else if (result.type() == typeid(float)) resultType = "double";
            }
        }
    }

    // When the declared return type is "any" or "void", infer the actual type
    // from the std::any value so callers get a properly-typed RuntimeValue
    if ((resultType == "any" || resultType == "void") && result.has_value()) {
        if (result.type() == typeid(int)) resultType = "int";
        else if (result.type() == typeid(double)) resultType = "double";
        else if (result.type() == typeid(std::string)) resultType = "string";
        else if (result.type() == typeid(bool)) resultType = "bool";
        else if (result.type() == typeid(float)) resultType = "double";
    }

    // `Array<T>` and `array<T>` are the same type; array values are tagged in lower case
    if (resultType.starts_with("Array<")) resultType[0] = 'a';

    // Some natives answer a `bool` question with 1 or 0
    if (resultType == "bool" && result.has_value() && result.type() == typeid(int)) {
        result = std::any_cast<int>(result) != 0;
    }

    // Trust the value over the declaration for numbers: math.min(1, 2) yields an int even
    // though std/math declares the function with double. Class instances are always objects.
    if (result.has_value()) {
        if (result.type() == typeid(std::shared_ptr<ClassInstance>)) resultType = "object";
        if (result.type() == typeid(int) && (resultType == "double" || resultType == "float")) resultType = "int";
        else if (result.type() == typeid(double) && (resultType == "int" || resultType == "float")) resultType = "double";
    }

    return RuntimeValue(result, resultType);
}

RuntimeValue Interpreter::callFunction(const std::string& name,
                                       const std::vector<RuntimeValue>& args) {
    if (functions.find(name) == functions.end()) {
        // Check if this is a native function from a loaded module (supports unqualified calls)
        auto& registry = NativeRegistry::getInstance();
        for (const auto& [modName, _] : moduleFunctions) {
            if (registry.isNative(modName, name)) {
                return evaluateNativeCall(modName, name, args);
            }
        }
        error("Undefined function: " + name);
    }

    Function& func = functions[name];

    // A call of an `async fn` starts it as a task and gives its Future
    if (func.isAsync && name != "main" && func.body && func.body->get()) {
        if (!asyncDirect) {
            return spawnTask([this, name, args]() {
                asyncDirect = true;
                return callFunction(name, args);
            }, args);
        }
        asyncDirect = false;
    }

    FrameGuard stackFrame(name, func.file);

    // Push debug call frame
    if (debugEngine_ && debugEngine_->isEnabled()) {
        debugEngine_->pushFrame(name, "", 0);
    }

    // Profiler hook
    Profiler::instance().enterFunction(name, "");

    // Check if this is "main" function - special case
    if (name == "main") {
        // Set interpreter reference for GUI callback dispatch
        extern void setGuiInterpreter(void* interp);
        setGuiInterpreter(this);

        enterScope();

        size_t deferBase = deferredStatements.size();
        auto frameEnv = currentEnv;
        try {
            if (func.body && func.body->get()) {
                for (const auto& stmt : *func.body->get()) {
                    if (stmt) stmt->accept(*this);
                }
            }
        } catch (ReturnException& ret) {
            runDeferred(deferBase, frameEnv);
            exitScope();
            if (debugEngine_ && debugEngine_->isEnabled()) debugEngine_->popFrame();
            Profiler::instance().exitFunction(name);
            return ret.value;
        }
        runDeferred(deferBase, frameEnv);

        exitScope();
        if (debugEngine_ && debugEngine_->isEnabled()) debugEngine_->popFrame();
        Profiler::instance().exitFunction(name);
        return RuntimeValue(std::any(0), "int");
    }

    // Regular function call
    enterScope();

    bindParameters(func.parameters, args, "function " + name);

    RuntimeValue result;
    size_t deferBase = deferredStatements.size();
    auto frameEnv = currentEnv;
    try {
        if (func.body && func.body->get()) {
            bool returned = false;
            for (const auto& stmt : *func.body->get()) {
                if (stmt && runReturning(stmt.get(), result)) { returned = true; break; }
            }
            if (!returned) result = RuntimeValue(std::any(), "void");
        } else {
            // Native function fallback
            // Try to find the function in NativeRegistry across all loaded modules
            auto& registry = NativeRegistry::getInstance();
            bool found = false;

            // Declared by a module and implemented by the interpreter itself
            {
                for (const auto& [modName, declared] : moduleFunctions) {
                    if (!declared.count(name)) continue;
                    if ((modName == "async" && callAsyncModule(name, args)) || callStdModule(modName, name, args)) {
                        result = lastValue;
                        found = true;
                        break;
                    }
                }
            }

            // Check all loaded modules (covers gui, collections, math, etc.)
            for (const auto& [modName, _] : moduleFunctions) {
                if (found) break;
                if (registry.isNative(modName, name)) {
                    result = evaluateNativeCall(modName, name, args);
                    found = true;
                    break;
                }
            }

            // Fallback: check common built-in modules
            if (!found) {
                std::vector<std::string> builtins = {"collections", "math", "io", "strings", "prelude"};
                for (const auto& mod : builtins) {
                    if (registry.isNative(mod, name)) {
                        result = evaluateNativeCall(mod, name, args);
                        found = true;
                        break;
                    }
                }
            }

            if (!found) {
                error("Function '" + name + "' is declared but not implemented in this build of Stratos");
            }
        }
    } catch (ReturnException& ret) {
        result = ret.value;
    }
    runDeferred(deferBase, frameEnv);

    exitScope();
    if (debugEngine_ && debugEngine_->isEnabled()) debugEngine_->popFrame();
    Profiler::instance().exitFunction(name);
    return result;
}

RuntimeValue Interpreter::callModuleFunction(const std::string& moduleName,
                                             const std::string& functionName,
                                             const std::vector<RuntimeValue>& args,
                                             FunctionDecl* funcDecl) {
    if (funcDecl->isAsync && funcDecl->body) {
        if (!asyncDirect) {
            return spawnTask([this, moduleName, functionName, args, funcDecl]() {
                asyncDirect = true;
                return callModuleFunction(moduleName, functionName, args, funcDecl);
            }, args);
        }
        asyncDirect = false;
    }

    // A declaration the interpreter implements itself (reached without the module prefix,
    // from inside the module that declares it)
    if (!funcDecl->body) {
        if (moduleName == "async" && callAsyncModule(functionName, args)) return lastValue;
        if (callStdModule(moduleName, functionName, args)) return lastValue;
    }

    // Save previous executing module context
    std::string previousModule = currentExecutingModule;
    currentExecutingModule = moduleName;

    FrameGuard stackFrame(moduleName == "main" ? functionName : moduleName + "." + functionName, &funcDecl->name.file);

    // Push debug frame
    if (debugEngine_ && debugEngine_->isEnabled()) {
        debugEngine_->pushFrame(moduleName + "::" + functionName,
                                funcDecl->name.file, funcDecl->name.line);
    }
    Profiler::instance().enterFunction(moduleName + "::" + functionName, funcDecl->name.file);

    // Create new scope for function execution
    enterScope();

    {
        std::vector<const Parameter*> parameters;
        for (const auto& param : funcDecl->parameters) parameters.push_back(&param);
        bindParameters(parameters, args, "function " + moduleName + "." + functionName);
    }

    // Execute function body
    RuntimeValue result;
    size_t deferBase = deferredStatements.size();
    auto frameEnv = currentEnv;
    try {
        if (funcDecl->body && !funcDecl->body->empty()) {
            bool returned = false;
            for (const auto& stmt : *funcDecl->body) {
                if (stmt && runReturning(stmt.get(), result)) { returned = true; break; }
            }
            if (!returned) result = RuntimeValue(std::any(), "void");
        } else {
            // Function has no body - it's a stub/declaration that should be native
            exitScope();
            if (debugEngine_ && debugEngine_->isEnabled()) debugEngine_->popFrame();
            Profiler::instance().exitFunction(moduleName + "::" + functionName);
            currentExecutingModule = previousModule;
            error("Function '" + moduleName + "::" + functionName + "' is declared but not implemented. "
                  "This may be a native function that requires C++ implementation.");
            return RuntimeValue(std::any(), "void");
        }
    } catch (ReturnException& ret) {
        result = ret.value;
    }
    runDeferred(deferBase, frameEnv);

    exitScope();

    // Pop debug frame
    if (debugEngine_ && debugEngine_->isEnabled()) debugEngine_->popFrame();
    Profiler::instance().exitFunction(moduleName + "::" + functionName);

    // Restore previous executing module context
    currentExecutingModule = previousModule;

    return result;
}

RuntimeValue Interpreter::instantiateClass(const std::string& className,
                                           const std::vector<RuntimeValue>& args) {
    if (classes.find(className) == classes.end()) {
        error("Undefined class: " + className);
    }

    // A std type that is declared without a constructor is made by its module's factory:
    // AtomicInt(5) is concurrent.newAtomicInt(5), Semaphore(2) is concurrent.newSemaphore(2).
    // Without this the value would be an empty object that none of its methods recognise.
    {
        const std::string module = classes[className].moduleName;
        if (!module.empty() && !findMethod(className, "constructor")) {
            const std::string factory = "new" + className;
            if (callStdModule(module, factory, args)) return lastValue;
            if (NativeRegistry::getInstance().isRegistered(module, factory)) {
                return evaluateNativeCall(module, factory, args);
            }
        }
    }

    std::vector<std::pair<std::string, RuntimeValue>> named;
    named.swap(pendingNamedArgs);

    // Create a new class instance
    auto instance = std::make_shared<ClassInstance>();
    instance->className = className;

    // Register with garbage collector for cycle detection
    gc.registerObject(instance);

    // Fields, inherited ones first: the declared initialiser, or the type's zero value
    std::vector<std::string> chain = lineage(className);
    for (auto ancestor = chain.rbegin(); ancestor != chain.rend(); ++ancestor) {
        const Class& cls = classes[*ancestor];
        if (!cls.methods) continue;
        for (const auto& member : cls.methods->get()) {
            auto* fieldDecl = dynamic_cast<VarDecl*>(member.get());
            if (!fieldDecl) continue;
            RuntimeValue initial;
            if (fieldDecl->initializer) {
                // Initialisers may refer to earlier fields through `this`
                auto savedEnv = currentEnv;
                enterScope();
                currentEnv->define("this", RuntimeValue(instance));
                try {
                    fieldDecl->initializer->accept(*this);
                } catch (...) {
                    currentEnv = savedEnv;
                    throw;
                }
                currentEnv = savedEnv;
                initial = lastValue;
            } else if (fieldDecl->typeName == "int") {
                initial = RuntimeValue(0);
            } else if (fieldDecl->typeName == "double" || fieldDecl->typeName == "float") {
                initial = RuntimeValue(0.0);
            } else if (fieldDecl->typeName == "string") {
                initial = RuntimeValue(std::string(""));
            } else if (fieldDecl->typeName == "bool") {
                initial = RuntimeValue(false);
            }
            instance->fields[fieldDecl->name.lexeme] = initial;
        }
    }

    // The class's own constructor, or the nearest inherited one
    std::string ownerClass;
    if (FunctionDecl* constructor = findMethod(className, "constructor", &ownerClass)) {
        pendingNamedArgs = std::move(named);
        callMethod(instance, constructor, ownerClass, args);
    } else if (!named.empty()) {
        error("Class " + className + " has no constructor to take the named argument '" + named[0].first + "'");
    }

    return RuntimeValue(instance);
}

bool Interpreter::isChannelValue(const RuntimeValue& value) {
    if (value.type == "Channel" || value.type.find("Channel") != std::string::npos) return true;
    if (auto* objPtr = std::get_if<std::shared_ptr<ClassInstance>>(&value.value)) {
        return *objPtr && (*objPtr)->className == "Channel";
    }
    return false;
}

bool Interpreter::isTruthy(const RuntimeValue& value) {
    if (value.type == "bool") {
        return value.asBool();
    } else if (value.type == "int") {
        return value.asInt() != 0;
    } else if (value.type == "double") {
        return value.asDouble() != 0.0;
    } else if (value.type == "string") {
        return !value.asString().empty();
    }
    return false;
}

void Interpreter::collectRoots(std::vector<RuntimeValue>& roots) {
    // Collect RuntimeValues from the active environment chain only
    // Walk from current environment up to root via parent pointers
    auto env = currentEnv;
    while (env) {
        for (const auto& var : env->variables) {
            roots.push_back(var.second);
        }
        env = env->parent;
    }

    // Add lastValue as a root (it might be on the "stack")
    if (lastValue.type == "object") {
        roots.push_back(lastValue);
    }

    // What tasks were started with, and what they produced
    for (const auto& [id, task] : tasks) {
        for (const auto& kept : task->roots) roots.push_back(kept);
        roots.push_back(task->value);
    }

    // Threads that are blocked or waiting for their turn
    for (const ThreadState* parked : parkedStates) {
        for (auto scope = parked->env; scope; scope = scope->parent) {
            for (const auto& var : scope->variables) {
                roots.push_back(var.second);
            }
        }
        if (parked->lastValue.type == "object") roots.push_back(parked->lastValue);
    }
}

void Interpreter::maybeCollectGarbage() {
    // Only collect if threshold is reached
    if (!gc.shouldCollect()) {
        return;
    }

    // Collect roots
    std::vector<RuntimeValue> roots;
    collectRoots(roots);

    // Run GC with timing
    auto start = std::chrono::high_resolution_clock::now();
    size_t collected = gc.collect(roots);
    auto end = std::chrono::high_resolution_clock::now();

    double pauseMs = std::chrono::duration<double, std::milli>(end - start).count();

    // Report to MemoryProfiler
    MemoryProfiler::instance().recordCollection(pauseMs, collected, collected);

    // Optional: print GC statistics in verbose mode
    // Uncomment for debugging:
    // if (collected > 0) {
    //     std::cerr << "[GC] Collected " << collected << " cyclic objects in "
    //               << pauseMs << "ms\n";
    // }
}

RuntimeValue Interpreter::executeCallback(const RuntimeValue& closureValue, const std::vector<RuntimeValue>& args) {
    if (closureValue.type != "function") {
        error("Attempt to call non-function type: " + closureValue.type);
    }

    // Extract the std::any from the variant, then cast to Closure
    auto* anyPtr = std::get_if<std::any>(&closureValue.value);
    if (!anyPtr) {
        error("Internal error: Function value is not stored as std::any");
        return RuntimeValue(); // Unreachable
    }
    
    auto closure = std::any_cast<std::shared_ptr<Closure>>(*anyPtr);

    if (closure->native) return closure->native(args);

    // A method read off an instance (`val f = obj.method;`)
    if (closure->method && closure->receiver) {
        return callMethod(closure->receiver, closure->method, closure->moduleName, args);
    }

    // A declared function held as a value
    if (!closure->functionName.empty()) {
        if (!closure->moduleName.empty()) {
            auto module = moduleFunctions.find(closure->moduleName);
            if (module != moduleFunctions.end()) {
                auto declared = module->second.find(closure->functionName);
                if (declared != module->second.end() && declared->second.get().body) {
                    return callModuleFunction(closure->moduleName, closure->functionName, args, &declared->second.get());
                }
            }
        }
        return callFunction(closure->functionName, args);
    }

    std::vector<std::pair<std::string, RuntimeValue>> named;
    named.swap(pendingNamedArgs);
    FrameGuard stackFrame("<function>", nullptr);

    // Save current environment (shared_ptr copy keeps it alive)
    auto previousEnv = currentEnv;

    // Switch to closure's captured environment
    currentEnv = closure->env;

    // Enter new scope for parameters
    enterScope();

    // Bind parameters: positional first, then any named arguments by parameter name
    for (size_t i = 0; i < closure->params.size() && i < args.size(); ++i) {
        currentEnv->define(closure->params[i].lexeme, args[i]);
    }
    for (auto& entry : named) {
        bool known = false;
        for (const auto& param : closure->params) known = known || param.lexeme == entry.first;
        if (!known) {
            currentEnv = previousEnv;
            error("Unknown argument name '" + entry.first + "' for this function value");
        }
        currentEnv->define(entry.first, entry.second);
    }

    // Execute body
    RuntimeValue result(std::any(), "void");
    size_t deferBase = deferredStatements.size();
    auto frameEnv = currentEnv;
    try {
        if (closure->body) {
            RuntimeValue returned;
            if (runReturning(&*closure->body, returned)) result = returned;
        }
    } catch (ReturnException& ret) {
        result = ret.value;
    }
    runDeferred(deferBase, frameEnv);

    // Exit parameter scope
    exitScope();

    // Restore original environment
    currentEnv = previousEnv;

    return result;
}

// A callback made from code that runs with the interpreter released (the HTTP server
// loop): takes the interpreter for the duration of the callback.
Interpreter::ForeignTurn::ForeignTurn(Interpreter& i) : interp(i), took(!i.holdsInterpreterLock()) {
    if (took) {
        interp.lockInterpreter();
        interp.currentEnv = interp.globalEnv;
        interp.lastValue = RuntimeValue();
    }
}

Interpreter::ForeignTurn::~ForeignTurn() {
    if (took) {
        interp.currentEnv = interp.globalEnv;
        interp.lastValue = RuntimeValue();
        interp.deferredStatements.clear();
        interp.pendingNamedArgs.clear();
        interp.unlockInterpreter();
    }
}

// Runs the middleware of a request and then its handler. Middleware is called with
// (req, res, next): calling next() runs the rest of the chain and returns when it has
// finished, so the code after next() sees the handler's response (as in Express or
// Koa). Middleware declared with only (req, res) continues unless it returns false.
// The same Request and Response objects go to every function of the chain.
void Interpreter::executeHttpChain(const std::vector<RuntimeValue>& middleware, const RuntimeValue* handler,
                                   HttpRequestInternal& req, HttpResponseInternal& res) {
    ForeignTurn turn(*this);

    auto textMap = [](const auto& entries) {
        std::unordered_map<std::string, std::any> out;
        for (const auto& [key, value] : entries) out[key] = value;
        return RuntimeValue(std::any(out), "map<string, string>");
    };
    auto reqObj = std::make_shared<ClassInstance>();
    reqObj->className = "Request";
    reqObj->fields["method"] = RuntimeValue(methodToString(req.method));
    reqObj->fields["url"] = RuntimeValue(req.url);
    reqObj->fields["path"] = RuntimeValue(req.path);
    reqObj->fields["query"] = RuntimeValue(req.query);
    reqObj->fields["body"] = RuntimeValue(req.body);
    reqObj->fields["remoteAddr"] = RuntimeValue(req.remoteAddr);
    reqObj->fields["headers"] = textMap(req.headers);
    reqObj->fields["queryParams"] = textMap(req.queryParams);
    reqObj->fields["pathParams"] = textMap(req.pathParams);
    reqObj->fields["params"] = textMap(req.pathParams);

    auto resObj = std::make_shared<ClassInstance>();
    resObj->className = "Response";
    resObj->fields["statusCode"] = RuntimeValue(res.statusCode);
    resObj->fields["body"] = RuntimeValue(res.body);
    if (res.headers.empty()) res.headers["Content-Type"] = "text/plain";
    resObj->fields["headers"] = textMap(res.headers);

    std::vector<RuntimeValue> args{RuntimeValue(reqObj), RuntimeValue(resObj)};
    std::function<void(size_t)> run = [&](size_t index) {
        if (index >= middleware.size()) {
            if (handler) executeCallback(*handler, args);
            return;
        }
        const RuntimeValue& current = middleware[index];
        bool takesNext = false;
        if (auto* held = std::get_if<std::any>(&current.value)) {
            if (auto* given = std::any_cast<std::shared_ptr<Closure>>(held)) takesNext = (*given)->params.size() >= 3;
        }
        if (!takesNext) {
            RuntimeValue result = executeCallback(current, args);
            if (!(result.type == "bool" && !result.asBool())) run(index + 1);
            return;
        }
        auto called = std::make_shared<bool>(false);
        auto nextClosure = std::make_shared<Closure>();
        nextClosure->body = nullptr;
        nextClosure->env = currentEnv;
        nextClosure->native = [&run, called, index](const std::vector<RuntimeValue>&) {
            if (!*called) { // a second next() does not run the chain again
                *called = true;
                run(index + 1);
            }
            return RuntimeValue();
        };
        std::vector<RuntimeValue> withNext = args;
        withNext.push_back(RuntimeValue(std::any(nextClosure), "function"));
        executeCallback(current, withNext);
        nextClosure->native = [](const std::vector<RuntimeValue>&) { return RuntimeValue(); }; // `run` ends with this request
    };

    try {
        run(0);
    } catch (const std::exception& e) {
        res.statusCode = 500;
        res.body = "{\"error\": \"" + std::string(e.what()) + "\"}";
        res.headers["Content-Type"] = "application/json";
        return;
    }

    auto& statusVal = resObj->fields["statusCode"];
    if (statusVal.type == "int") res.statusCode = statusVal.asInt();
    auto& bodyVal = resObj->fields["body"];
    if (bodyVal.type == "string") res.body = bodyVal.asString();
    auto& headersVal = resObj->fields["headers"];
    if (auto* anyPtr = std::get_if<std::any>(&headersVal.value)) {
        if (auto* headers = std::any_cast<std::unordered_map<std::string, std::any>>(anyPtr)) {
            for (const auto& [key, value] : *headers) {
                if (value.type() == typeid(std::string)) res.headers[key] = std::any_cast<std::string>(value);
            }
        }
    }
}

// --- Threads -----------------------------------------------------------------
//
// One thread interprets at a time: it holds interpreterMutex. The thread that created
// the interpreter holds it from construction; a goroutine takes it when it first runs.
// A thread gives it up only where it blocks (channel receive, WaitGroup.wait,
// Mutex.lock, sleep, joining threads) and, when another thread is waiting, between loop
// iterations. Whenever a thread gives the lock up it parks its execution state (scope,
// pending defers, ...) and puts it back on return, so threads never see each other's.

// Thrown inside a goroutine that is still blocked when the program ends
struct GoroutineShutdown {};

bool Interpreter::holdsInterpreterLock() const {
    return lockHolder.load() == std::this_thread::get_id();
}

void Interpreter::lockInterpreter() {
    lockWaiters.fetch_add(1);
    interpreterMutex.lock();
    lockWaiters.fetch_sub(1);
    lockSwitches.fetch_add(1);
    lockHolder.store(std::this_thread::get_id());
}

void Interpreter::unlockInterpreter() {
    lockHolder.store(std::thread::id());
    interpreterMutex.unlock();
}

void Interpreter::parkThreadState(ThreadState& state) {
    state.env = std::move(currentEnv);
    state.lastValue = std::move(lastValue);
    state.deferred = std::move(deferredStatements);
    state.executingModule = std::move(currentExecutingModule);
    state.namedArgs = std::move(pendingNamedArgs);
    deferredStatements.clear();
    pendingNamedArgs.clear();
    currentExecutingModule.clear();
    lastValue = RuntimeValue();
    currentEnv = globalEnv;
    parkedStates.push_back(&state);
}

void Interpreter::resumeThreadState(ThreadState& state) {
    parkedStates.erase(std::remove(parkedStates.begin(), parkedStates.end(), &state), parkedStates.end());
    currentEnv = std::move(state.env);
    lastValue = std::move(state.lastValue);
    deferredStatements = std::move(state.deferred);
    currentExecutingModule = std::move(state.executingModule);
    pendingNamedArgs = std::move(state.namedArgs);
}

// Runs code that blocks without touching interpreter state (sleep, joining threads)
// with the lock released, so other threads can interpret meanwhile.
void Interpreter::runUnlocked(const std::function<void()>& blocking) {
    if (!holdsInterpreterLock()) {
        blocking();
        return;
    }
    ThreadState state;
    parkThreadState(state);
    unlockInterpreter();
    try {
        blocking();
    } catch (...) {
        lockInterpreter();
        resumeThreadState(state);
        throw;
    }
    lockInterpreter();
    resumeThreadState(state);
}

// Lets a thread that is waiting for the lock run. Called between loop iterations, so a
// loop that polls (`while !done { }`, `loop { select { ... } }`) cannot starve the others.
void Interpreter::yieldInterpreter() {
    if (std::this_thread::get_id() == mainThreadId) {
        if (!signalHandlers.empty()) dispatchSignals();
    } else if (shuttingDown && holdsInterpreterLock()) {
        throw GoroutineShutdown{}; // the program is ending: stop a loop that would never end
    }
    if (lockWaiters.load(std::memory_order_relaxed) == 0 || !holdsInterpreterLock()) return;
    ThreadState state;
    parkThreadState(state);
    unsigned long seen = lockSwitches.load();
    unlockInterpreter();
    // std::mutex is not fair: wait until a waiting thread has actually taken the lock
    for (int spins = 0; spins < 1000 && lockSwitches.load() == seen && lockWaiters.load() > 0; ++spins) {
        std::this_thread::yield();
    }
    lockInterpreter();
    resumeThreadState(state);
}

// Called when a thread is about to block or has ended. If every thread the interpreter
// manages is now blocked and none of them can proceed, nothing will ever wake them:
// during the program that is a deadlock (reported in the main thread); once main() has
// returned, the goroutines still blocked are told to stop.
void Interpreter::checkAllBlocked() {
    if (unmanagedThreads.load() > 0) return; // worker pool and pipeline threads may still act
    if (static_cast<int>(waiters.size()) < managedThreads) return;
    for (const auto* ready : waiters) {
        if ((*ready)()) return;
    }
    if (mainFinishing) {
        shuttingDown = true;
    } else {
        deadlockDetected = true;
    }
    interpreterChanged.notify_all();
}

// Blocks the calling thread until `ready()` holds. `ready` is evaluated with the lock
// held; whoever changes what it reads calls interpreterChanged.notify_all().
void Interpreter::waitUntil(const std::function<bool()>& ready, const std::string& what) {
    if (ready()) return;
    if (!holdsInterpreterLock()) {
        // A thread the interpreter does not manage (an HTTP handler, a GUI callback)
        while (!ready() && !shuttingDown) {
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
        return;
    }
    bool isMain = std::this_thread::get_id() == mainThreadId;
    ThreadState state;
    parkThreadState(state);
    waiters.push_back(&ready);
    checkAllBlocked();
    {
        std::unique_lock<std::mutex> lock(interpreterMutex, std::adopt_lock);
        lockHolder.store(std::thread::id());
        interpreterChanged.wait(lock, [&]() {
            return ready() || (isMain ? deadlockDetected : shuttingDown);
        });
        lockSwitches.fetch_add(1);
        lockHolder.store(std::this_thread::get_id());
        lock.release();
    }
    waiters.erase(std::remove(waiters.begin(), waiters.end(), &ready), waiters.end());
    resumeThreadState(state);
    if (ready()) return;
    if (isMain) {
        deadlockDetected = false;
        error("Deadlock: " + what + " can never finish, because no goroutine is left that could make it");
    }
    throw GoroutineShutdown{};
}

// The queue of a channel object (created on first use)
static std::vector<RuntimeValue>& channelQueue(const std::shared_ptr<ClassInstance>& channel) {
    auto it = channel->fields.find("__queue");
    if (it != channel->fields.end()) {
        if (auto* anyPtr = std::get_if<std::any>(&it->second.value)) {
            if (auto* queue = std::any_cast<std::vector<RuntimeValue>>(anyPtr)) return *queue;
        }
    }
    channel->fields["__queue"] = RuntimeValue(std::any(std::vector<RuntimeValue>{}), "array<any>");
    return *std::any_cast<std::vector<RuntimeValue>>(std::get_if<std::any>(&channel->fields["__queue"].value));
}

static bool channelClosed(const std::shared_ptr<ClassInstance>& channel) {
    auto it = channel->fields.find("closed");
    return it != channel->fields.end() && std::holds_alternative<bool>(it->second.value) &&
           std::get<bool>(it->second.value);
}

void Interpreter::channelSend(const std::shared_ptr<ClassInstance>& channel, const RuntimeValue& value) {
    channelQueue(channel).push_back(value);
    interpreterChanged.notify_all();
}

void Interpreter::channelClose(const std::shared_ptr<ClassInstance>& channel) {
    channel->fields["closed"] = RuntimeValue(true);
    interpreterChanged.notify_all();
}

// Takes the next value, waiting for one if the channel is empty. A channel that is
// closed and empty gives None (as does the results channel of a worker pool that has
// no job left to finish).
RuntimeValue Interpreter::channelReceive(const std::shared_ptr<ClassInstance>& channel) {
    std::shared_ptr<WorkerPool> pool;
    auto poolIt = channel->fields.find("__poolId");
    if (poolIt != channel->fields.end() && poolIt->second.type == "int") {
        int id = poolIt->second.asInt();
        if (id >= 0 && id < static_cast<int>(workerPools.size())) pool = workerPools[id];
    }
    auto drained = [&]() {
        if (channelClosed(channel)) return true;
        if (!pool) return false;
        std::lock_guard<std::mutex> lock(pool->poolMutex);
        return pool->jobQueue.empty() && pool->activeWorkers == 0;
    };
    waitUntil([&]() { return !channelQueue(channel).empty() || drained(); }, "receive()");
    auto& queue = channelQueue(channel);
    if (queue.empty()) return RuntimeValue();
    RuntimeValue value = queue.front();
    queue.erase(queue.begin());
    interpreterChanged.notify_all();
    return value;
}

void Interpreter::spawnGoroutine(const RuntimeValue& closureValue) {
    if (closureValue.type != "function" || !std::holds_alternative<std::any>(closureValue.value)) {
        error("'go' requires a function call or function value");
        return;
    }
    std::string module = currentExecutingModule;
    managedThreads++;
    liveGoroutines++;
    goroutines.emplace_back([this, closureValue, module]() {
        lockInterpreter();
        if (!shuttingDown) {
            // This thread's own execution state
            currentEnv = globalEnv;
            lastValue = RuntimeValue();
            deferredStatements.clear();
            pendingNamedArgs.clear();
            currentExecutingModule = module;
            try {
                executeCallback(closureValue, {});
            } catch (GoroutineShutdown&) {
            } catch (ReturnException&) {
            } catch (ThrowException& thrown) {
                std::string text;
                try { text = stringify(thrown.value); } catch (...) { text = "<value>"; }
                std::cerr << "Error in goroutine: uncaught " << text << std::endl;
            } catch (std::exception& e) {
                std::cerr << "Error in goroutine: " << e.what() << std::endl;
            } catch (...) {
            }
            currentEnv = globalEnv;
            lastValue = RuntimeValue();
            deferredStatements.clear();
            pendingNamedArgs.clear();
            currentExecutingModule.clear();
        }
        liveGoroutines--;
        managedThreads--;
        checkAllBlocked();
        interpreterChanged.notify_all();
        unlockInterpreter();
    });
}

// --- Tasks: async functions, Futures, async.all / race / timeout ---

std::shared_ptr<Interpreter::TaskState> Interpreter::taskOf(const RuntimeValue& value) {
    auto* object = std::get_if<std::shared_ptr<ClassInstance>>(&value.value);
    if (!object || !*object || (*object)->className != "Future") return nullptr;
    auto id = (*object)->fields.find("__task");
    if (id == (*object)->fields.end() || id->second.type != "int") return nullptr;
    auto task = tasks.find(id->second.asInt());
    return task == tasks.end() ? nullptr : task->second;
}

// Runs `body` on its own thread (one at a time with the others, like a goroutine) and
// gives the Future that will hold its result. `keep` are values the task needs alive.
// The task the current thread runs (none on the main thread and in goroutines)
static thread_local std::weak_ptr<void> currentTaskOfThread;

void Interpreter::abandonTask(const std::shared_ptr<TaskState>& state) {
    if (!state || state->done) return;
    std::vector<std::shared_ptr<TaskState>> pending = {state};
    while (!pending.empty()) {
        auto task = pending.back();
        pending.pop_back();
        task->observed = true;
        if (task->counted && !task->done) {
            task->counted = false;
            liveGoroutines--;
        }
        for (const auto& other : tasks) {
            if (!other.second->done && other.second->counted && other.second->parent.lock() == task) {
                pending.push_back(other.second);
            }
        }
    }
    checkAllBlocked();
    interpreterChanged.notify_all();
}

RuntimeValue Interpreter::spawnTask(std::function<RuntimeValue()> body, std::vector<RuntimeValue> keep, bool daemon) {
    // Threads of finished tasks are joined here, and their records dropped once the
    // Future is gone
    for (auto thread = goroutines.begin(); thread != goroutines.end();) {
        auto finished = std::find(finishedTaskThreads.begin(), finishedTaskThreads.end(), thread->get_id());
        if (finished == finishedTaskThreads.end()) { ++thread; continue; }
        finishedTaskThreads.erase(finished);
        thread->join();
        thread = goroutines.erase(thread);
    }
    for (auto task = tasks.begin(); task != tasks.end();) {
        if (task->second->done && task->second->future.expired()) {
            reportLostFailure(*task->second);
            task = tasks.erase(task);
        } else {
            ++task;
        }
    }

    auto state = std::make_shared<TaskState>();
    auto scope = snapshotScope();
    for (const auto& variable : scope->variables) keep.push_back(variable.second);
    state->roots = std::move(keep);

    auto future = std::make_shared<ClassInstance>();
    future->className = "Future";
    int id = nextTaskId++;
    future->fields["__task"] = RuntimeValue(id);
    state->future = future;
    tasks[id] = state;

    std::string module = currentExecutingModule;
    std::vector<std::pair<std::string, RuntimeValue>> named;
    named.swap(pendingNamedArgs);
    // The program does not wait for a daemon task (a timer) before it exits, nor for
    // one started by a task it has stopped waiting for
    managedThreads++;
    auto parent = std::static_pointer_cast<TaskState>(currentTaskOfThread.lock());
    state->parent = parent;
    state->counted = !daemon && !(parent && !parent->counted && parent->observed && !parent->done);
    if (state->counted) liveGoroutines++;
    goroutines.emplace_back([this, state, body, module, scope, named]() {
        lockInterpreter();
        currentTaskOfThread = state;
        if (!shuttingDown) {
            currentEnv = scope;
            lastValue = RuntimeValue();
            deferredStatements.clear();
            pendingNamedArgs = named;
            currentExecutingModule = module;
            asyncDirect = false;
            state->started = true;
            interpreterChanged.notify_all();
            try {
                state->value = body();
            } catch (GoroutineShutdown&) {
                state->failed = true;
                state->errorText = "Runtime error: the task was stopped before it finished";
                state->observed = true; // stopped at program exit: nothing to report
            } catch (ReturnException& returned) {
                state->value = returned.value;
            } catch (ThrowException& thrown) {
                state->failed = true;
                state->thrown = true;
                state->value = thrown.value;
            } catch (std::exception& e) {
                state->failed = true;
                state->errorText = e.what();
            } catch (...) {
                state->failed = true;
                state->errorText = "Runtime error: the task failed";
            }
            currentEnv = globalEnv;
            lastValue = RuntimeValue();
            deferredStatements.clear();
            pendingNamedArgs.clear();
            currentExecutingModule.clear();
            asyncDirect = false;
        } else {
            state->failed = true;
            state->errorText = "Runtime error: the task was stopped before it started";
            state->observed = true;
        }
        state->done = true;
        state->roots.clear();
        finishedTaskThreads.push_back(std::this_thread::get_id());
        if (state->counted) liveGoroutines--;
        state->counted = false;
        managedThreads--;
        checkAllBlocked();
        interpreterChanged.notify_all();
        unlockInterpreter();
    });
    // The task runs first, up to the point where it has to wait: tasks start in the
    // order they are created
    if (holdsInterpreterLock()) {
        try {
            waitUntil([&]() { return state->started || state->done; }, "starting a task");
        } catch (GoroutineShutdown&) {
        }
    }
    return RuntimeValue(future);
}

// A task that failed and whose Future nobody awaited: say so rather than lose the error.
void Interpreter::reportLostFailure(TaskState& state) {
    if (!state.done || !state.failed || state.observed) return;
    state.observed = true;
    std::string text = state.errorText;
    if (state.thrown) {
        try { text = "uncaught " + stringify(state.value); } catch (...) { text = "uncaught <value>"; }
    }
    std::cerr << "Error in async task (never awaited): " << text << std::endl;
}

// The result of a Future, waiting for it if need be; any other value is returned as is.
RuntimeValue Interpreter::awaitTask(const RuntimeValue& value) {
    auto state = taskOf(value);
    if (!state) return value;
    waitUntil([&]() { return state->done; }, "await");
    if (!state->done) throw GoroutineShutdown();
    if (state->failed) {
        state->observed = true;
        if (state->thrown) throw ThrowException(state->value);
        throw std::runtime_error(state->errorText);
    }
    return state->value;
}

// A Future for `item`: itself if it is one, the call of it if it is a function,
// otherwise a finished Future holding the value.
RuntimeValue Interpreter::toTask(const RuntimeValue& item) {
    if (taskOf(item)) return item;
    if (item.type == "function") {
        RuntimeValue started = spawnTask([this, item]() { return awaitTask(executeCallback(item, {})); }, {item});
        return started;
    }
    return spawnTask([item]() { return item; }, {item});
}

// then / catch / await / isDone on a Future. Returns false for anything else.
bool Interpreter::callFutureMethod(const RuntimeValue& future, const std::string& method,
                                   const std::vector<RuntimeValue>& args) {
    auto state = taskOf(future);
    if (!state) return false;
    if (method == "await" || method == "get") {
        lastValue = awaitTask(future);
        return true;
    }
    if (method == "isDone") {
        lastValue = RuntimeValue(state->done);
        return true;
    }
    if (method == "then" || method == "catch") {
        if (args.empty() || args[0].type != "function") error(method + "() requires a function argument");
        RuntimeValue handler = args[0];
        bool onError = method == "catch";
        lastValue = spawnTask([this, future, handler, onError]() {
            RuntimeValue result;
            if (!onError) {
                result = awaitTask(future);
                return awaitTask(executeCallback(handler, {result}));
            }
            RuntimeValue problem;
            try {
                return awaitTask(future);
            } catch (GoroutineShutdown&) {
                throw;
            } catch (ThrowException& thrown) {
                problem = thrown.value;
            } catch (ReturnException&) {
                throw;
            } catch (std::runtime_error& e) {
                problem = makeErrorObject(e.what());
            }
            return awaitTask(executeCallback(handler, {problem}));
        }, {future, handler});
        return true;
    }
    return false;
}

// async.all / race / timeout / run / spawn. Returns false for other functions of the module.
bool Interpreter::callAsyncModule(const std::string& function, const std::vector<RuntimeValue>& args) {
    if (function == "run" || function == "start") {
        if (args.empty() || args[0].type != "function") error("async." + function + "() requires a function argument");
        lastValue = toTask(args[0]);
        return true;
    }
    if (function == "spawn") {
        if (args.empty() || args[0].type != "function") error("async.spawn() requires a function argument");
        spawnGoroutine(args[0]);
        lastValue = RuntimeValue();
        return true;
    }
    if (function == "all" || function == "race") {
        std::vector<RuntimeValue> items;
        if (args.empty() || !arrayElements(args[0], items)) {
            error("async." + function + "() requires an array of Futures or functions");
        }
        std::vector<RuntimeValue> futures;
        for (const auto& item : items) futures.push_back(toTask(item));
        RuntimeValue holder = makeArray(futures, "array<any>");
        RuntimeValue combined = spawnTask([this, futures, function]() {
            if (function == "all") {
                // Every result, in the order given; the first failure (in that order) is rethrown
                std::vector<RuntimeValue> results;
                for (const auto& future : futures) results.push_back(awaitTask(future));
                return makeArray(results, "array<any>");
            }
            if (futures.empty()) error("async.race() needs at least one task");
            // The first task to finish decides, whether it succeeded or failed
            std::shared_ptr<TaskState> winner;
            auto finished = [&]() {
                for (const auto& future : futures) {
                    auto state = taskOf(future);
                    if (state && state->done) { winner = state; return true; }
                }
                return false;
            };
            waitUntil(finished, "async.race");
            if (!winner) throw GoroutineShutdown();
            // The others lost: the program does not wait for them
            for (const auto& future : futures) {
                if (taskOf(future) != winner) abandonTask(taskOf(future));
            }
            for (const auto& future : futures) {
                if (taskOf(future) == winner) return awaitTask(future);
            }
            return RuntimeValue();
        }, {holder});
        lastValue = combined;
        return true;
    }
    if (function == "timeout") {
        // timeout(task, ms) or timeout(ms, task): the task's result, or an error after ms
        if (args.size() < 2) error("async.timeout() requires a task and a number of milliseconds");
        const RuntimeValue& first = args[0].type == "int" ? args[1] : args[0];
        const RuntimeValue& limit = args[0].type == "int" ? args[0] : args[1];
        if (limit.type != "int") error("async.timeout() requires a number of milliseconds");
        int ms = limit.asInt();
        RuntimeValue future = toTask(first);
        lastValue = spawnTask([this, future, ms]() {
            auto state = taskOf(future);
            auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(ms);
            while (state && !state->done && std::chrono::steady_clock::now() < deadline) {
                if (shuttingDown) throw GoroutineShutdown();
                runUnlocked([]() { std::this_thread::sleep_for(std::chrono::milliseconds(1)); });
            }
            if (state && !state->done) {
                abandonTask(state); // it may go on, but nothing waits for it
                throw ThrowException(makeErrorObject("Timed out after " + std::to_string(ms) + " ms"));
            }
            return awaitTask(future);
        }, {future});
        return true;
    }
    return false;
}

// --- The parts of std that need the interpreter: time, synchronisation, files, processes ---

static std::atomic<bool> g_signalPending{false};
static std::atomic<bool> g_signalRaised[65];
static void noteSignal(int sig) {
    if (sig >= 0 && sig < 65) g_signalRaised[sig].store(true);
    g_signalPending.store(true);
}

// Runs the handlers of signals that arrived (registered with os.signal). Called from
// the main thread between loop iterations.
void Interpreter::dispatchSignals() {
    if (!g_signalPending.exchange(false)) return;
    for (int sig = 0; sig < 65; ++sig) {
        if (!g_signalRaised[sig].exchange(false)) continue;
        auto handler = signalHandlers.find(sig);
        if (handler == signalHandlers.end()) continue;
        RuntimeValue saved = lastValue;
        executeCallback(handler->second, {RuntimeValue(sig)});
        lastValue = saved;
    }
}

// Days since 1970-01-01 of a civil date, and back (proleptic Gregorian calendar, UTC).
static long long daysFromCivil(long long y, int m, int d) {
    y -= m <= 2;
    long long era = (y >= 0 ? y : y - 399) / 400;
    long long yoe = y - era * 400;
    long long doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    long long doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + doe - 719468;
}
struct CivilTime { long long year; int month, day, hour, minute, second, millisecond, weekday; };
static CivilTime civilFromMillis(long long ms) {
    long long days = ms >= 0 ? ms / 86400000 : -((-ms + 86399999) / 86400000);
    long long rest = ms - days * 86400000;
    long long z = days + 719468;
    long long era = (z >= 0 ? z : z - 146096) / 146097;
    long long doe = z - era * 146097;
    long long yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    long long y = yoe + era * 400;
    long long doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    long long mp = (5 * doy + 2) / 153;
    CivilTime t;
    t.day = static_cast<int>(doy - (153 * mp + 2) / 5 + 1);
    t.month = static_cast<int>(mp < 10 ? mp + 3 : mp - 9);
    t.year = y + (t.month <= 2);
    t.hour = static_cast<int>(rest / 3600000);
    t.minute = static_cast<int>(rest / 60000 % 60);
    t.second = static_cast<int>(rest / 1000 % 60);
    t.millisecond = static_cast<int>(rest % 1000);
    t.weekday = static_cast<int>(((days % 7) + 11) % 7); // 0 = Sunday
    return t;
}
static const char* const kMonths[] = {"January", "February", "March", "April", "May", "June", "July",
                                      "August", "September", "October", "November", "December"};
static const char* const kDays[] = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};
// The pieces of a Go-style layout ("2006-01-02 15:04:05"), longest first. The single
// digits are the unpadded month, day, hour (of 12), minute and second.
static const char* const kLayoutTokens[] = {"January", "Monday", "2006", "Z07:00", "-07:00", "-0700", ".000", "MST",
                                            "Jan", "Mon", "01", "02", "_2", "15", "03", "04", "05", "06", "PM", "pm",
                                            "1", "2", "3", "4", "5"};

static std::string formatTime(long long ms, const std::string& layout) {
    CivilTime t = civilFromMillis(ms);
    auto two = [](int n) { return (n < 10 ? "0" : "") + std::to_string(n); };
    std::string out;
    for (size_t i = 0; i < layout.size();) {
        std::string token;
        for (const char* candidate : kLayoutTokens) {
            if (layout.compare(i, std::strlen(candidate), candidate) == 0) { token = candidate; break; }
        }
        if (token.empty()) { out += layout[i++]; continue; }
        i += token.size();
        int hour12 = t.hour % 12 == 0 ? 12 : t.hour % 12;
        if (token == "2006") out += std::to_string(t.year);
        else if (token == "06") out += two(static_cast<int>(t.year % 100));
        else if (token == "01") out += two(t.month);
        else if (token == "02") out += two(t.day);
        else if (token == "_2") out += (t.day < 10 ? " " : "") + std::to_string(t.day);
        else if (token == "1") out += std::to_string(t.month);
        else if (token == "2") out += std::to_string(t.day);
        else if (token == "3") out += std::to_string(hour12);
        else if (token == "4") out += std::to_string(t.minute);
        else if (token == "5") out += std::to_string(t.second);
        else if (token == "15") out += two(t.hour);
        else if (token == "03") out += two(hour12);
        else if (token == "04") out += two(t.minute);
        else if (token == "05") out += two(t.second);
        else if (token == "PM") out += t.hour >= 12 ? "PM" : "AM";
        else if (token == "pm") out += t.hour >= 12 ? "pm" : "am";
        else if (token == "January") out += kMonths[t.month - 1];
        else if (token == "Jan") out += std::string(kMonths[t.month - 1]).substr(0, 3);
        else if (token == "Monday") out += kDays[t.weekday];
        else if (token == "Mon") out += std::string(kDays[t.weekday]).substr(0, 3);
        else if (token == "MST") out += "UTC";
        else if (token == "Z07:00") out += "Z";
        else if (token == "-07:00") out += "+00:00";
        else if (token == "-0700") out += "+0000";
        else if (token == ".000") out += "." + std::string(t.millisecond < 100 ? (t.millisecond < 10 ? "00" : "0") : "") + std::to_string(t.millisecond);
    }
    return out;
}

// Reads `value` against a layout; false (with `problem`) if it does not fit.
static bool parseTime(const std::string& value, const std::string& layout, long long& ms, std::string& problem) {
    long long year = 1970;
    int month = 1, day = 1, hour = 0, minute = 0, second = 0, millisecond = 0;
    bool pm = false, twelveHour = false;
    size_t v = 0;
    auto number = [&](size_t maxDigits, int& out) {
        size_t start = v;
        while (v < value.size() && v - start < maxDigits && std::isdigit(static_cast<unsigned char>(value[v]))) v++;
        if (v == start) return false;
        out = std::stoi(value.substr(start, v - start));
        return true;
    };
    auto name = [&](const char* const* names, int count, bool shortForm, int& out) {
        for (int i = 0; i < count; ++i) {
            std::string candidate = shortForm ? std::string(names[i]).substr(0, 3) : names[i];
            if (value.compare(v, candidate.size(), candidate) == 0) { v += candidate.size(); out = i; return true; }
        }
        return false;
    };
    for (size_t i = 0; i < layout.size();) {
        std::string token;
        for (const char* candidate : kLayoutTokens) {
            if (layout.compare(i, std::strlen(candidate), candidate) == 0) { token = candidate; break; }
        }
        if (token.empty()) {
            if (v >= value.size() || value[v] != layout[i]) {
                problem = "expected '" + std::string(1, layout[i]) + "' at position " + std::to_string(v);
                return false;
            }
            ++i; ++v;
            continue;
        }
        i += token.size();
        bool ok = true;
        int scratch = 0;
        if (token == "2006") { int y = 0; ok = number(4, y); year = y; }
        else if (token == "06") { int y = 0; ok = number(2, y); year = 2000 + y; }
        else if (token == "01") ok = number(2, month);
        else if (token == "02") ok = number(2, day);
        else if (token == "_2") { if (v < value.size() && value[v] == ' ') v++; ok = number(2, day); }
        else if (token == "1") ok = number(2, month);
        else if (token == "2") ok = number(2, day);
        else if (token == "3") { ok = number(2, hour); twelveHour = true; }
        else if (token == "4") ok = number(2, minute);
        else if (token == "5") ok = number(2, second);
        else if (token == "15") ok = number(2, hour);
        else if (token == "03") { ok = number(2, hour); twelveHour = true; }
        else if (token == "04") ok = number(2, minute);
        else if (token == "05") ok = number(2, second);
        else if (token == "PM" || token == "pm") {
            std::string half = value.substr(v, 2);
            for (char& c : half) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
            ok = half == "AM" || half == "PM";
            pm = half == "PM";
            twelveHour = true;
            v += 2;
        }
        else if (token == "January") { ok = name(kMonths, 12, false, scratch); month = scratch + 1; }
        else if (token == "Jan") { ok = name(kMonths, 12, true, scratch); month = scratch + 1; }
        else if (token == "Monday") ok = name(kDays, 7, false, scratch);
        else if (token == "Mon") ok = name(kDays, 7, true, scratch);
        else if (token == "MST") { ok = value.compare(v, 3, "UTC") == 0; v += 3; }
        else if (token == "Z07:00") { ok = v < value.size() && value[v] == 'Z'; v += 1; }
        else if (token == "-07:00") { ok = value.compare(v, 6, "+00:00") == 0; v += 6; }
        else if (token == "-0700") { ok = value.compare(v, 5, "+0000") == 0; v += 5; }
        else if (token == ".000") { ok = v < value.size() && value[v] == '.'; v += 1; ok = ok && number(3, millisecond); }
        if (!ok) {
            problem = "'" + value + "' does not match the layout '" + layout + "' at position " + std::to_string(v);
            return false;
        }
    }
    if (v != value.size()) { problem = "unexpected text after position " + std::to_string(v); return false; }
    if (twelveHour) hour = hour % 12 + (pm ? 12 : 0);
    if (month < 1 || month > 12 || day < 1 || day > 31 || hour > 23 || minute > 59 || second > 59) {
        problem = "'" + value + "' is not a valid date or time";
        return false;
    }
    ms = daysFromCivil(year, month, day) * 86400000LL + hour * 3600000LL + minute * 60000LL + second * 1000LL + millisecond;
    return true;
}

static RuntimeValue makeTimeValue(long long ms) {
    auto instance = std::make_shared<ClassInstance>();
    instance->className = "Time";
    instance->fields["millis"] = makeInteger(ms);
    instance->fields["timestamp"] = makeInteger(ms >= 0 ? ms / 1000 : -((-ms + 999) / 1000));
    return RuntimeValue(instance);
}
static RuntimeValue makeDurationValue(long long ms) {
    auto instance = std::make_shared<ClassInstance>();
    instance->className = "Duration";
    instance->fields["value"] = makeInteger(ms);
    return RuntimeValue(instance);
}
static long long integerOf(const RuntimeValue& v) {
    return isWideInt(v) ? wideIntOf(v) : static_cast<long long>(v.asInt());
}
static long long timeMillisOf(const std::shared_ptr<ClassInstance>& time) {
    auto millis = time->fields.find("millis");
    if (millis != time->fields.end()) return integerOf(millis->second);
    auto seconds = time->fields.find("timestamp");
    return seconds != time->fields.end() ? integerOf(seconds->second) * 1000 : 0;
}
static long long nowMillis() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
}

// The bytes of a string or of an array of bytes.
std::string Interpreter::bytesOf(const RuntimeValue& value, const std::string& what) {
    if (value.type == "string") return value.asString();
    std::vector<RuntimeValue> items;
    if (!arrayElements(value, items)) error(what + " requires a string or an array of bytes");
    std::string out;
    for (const auto& item : items) out += static_cast<char>(item.asInt());
    return out;
}

// A length of time in milliseconds: a Duration, or a plain number of milliseconds.
long long Interpreter::durationMillis(const RuntimeValue& value, const std::string& what) {
    if (value.type == "int" || isWideInt(value)) return integerOf(value);
    if (value.type == "double") return static_cast<long long>(value.asDouble());
    if (value.type == "object" && value.asObject()->className == "Duration") {
        return integerOf(value.asObject()->fields["value"]);
    }
    error(what + " requires a Duration or a number of milliseconds");
    return 0;
}

// Sleeps without holding the interpreter, in slices so that program exit is not held up.
// Returns false if `stopped` became true first.
bool Interpreter::sleepSliced(long long ms, const std::function<bool()>& stopped) {
    auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(ms);
    while (true) {
        if (shuttingDown) throw GoroutineShutdown{};
        if (stopped && stopped()) return false;
        auto left = std::chrono::duration_cast<std::chrono::milliseconds>(deadline - std::chrono::steady_clock::now()).count();
        if (left <= 0) return true;
        long long slice = std::min<long long>(left, 5);
        runUnlocked([slice]() { std::this_thread::sleep_for(std::chrono::milliseconds(slice)); });
    }
}

// Sleeps without holding the interpreter. The main thread sleeps in one piece; other
// threads in slices, so that they stop when the program ends.
void Interpreter::sleepFor(long long ms) {
    if (std::this_thread::get_id() == mainThreadId) {
        runUnlocked([ms]() { std::this_thread::sleep_for(std::chrono::milliseconds(ms)); });
    } else {
        sleepSliced(ms, nullptr);
    }
}

// A channel that receives the time (a Time) after `ms`: once, or every `ms` when
// `repeat`. It stops when `owner` (a Timer or Ticker) has been stopped.
RuntimeValue Interpreter::startTimer(long long ms, bool repeat, const std::shared_ptr<ClassInstance>& owner) {
    auto channelObject = std::make_shared<ClassInstance>();
    channelObject->className = "Channel";
    channelObject->fields["closed"] = RuntimeValue(false);
    channelObject->fields["__queue"] = RuntimeValue(std::any(std::vector<RuntimeValue>{}), "array<any>");
    RuntimeValue channel(channelObject);
    if (repeat && ms <= 0) error("A ticker needs an interval greater than 0");
    int generation = owner && owner->fields.count("__generation") ? owner->fields["__generation"].asInt() : 0;
    auto stopped = [owner, generation]() {
        if (!owner) return false;
        auto flag = owner->fields.find("__stopped");
        if (flag != owner->fields.end() && flag->second.type == "bool" && flag->second.asBool()) return true;
        auto current = owner->fields.find("__generation");
        return current != owner->fields.end() && current->second.asInt() != generation;
    };
    std::vector<RuntimeValue> keep{channel};
    if (owner) keep.push_back(RuntimeValue(owner));
    spawnTask([this, channelObject, ms, repeat, stopped]() {
        do {
            if (!sleepSliced(ms, stopped)) break;
            channelSend(channelObject, makeTimeValue(nowMillis()));
        } while (repeat);
        return RuntimeValue();
    }, keep, true);
    return channel;
}

// time.after(d): a channel that receives the time once, after d.
RuntimeValue Interpreter::timeAfter(const RuntimeValue& duration) {
    return startTimer(durationMillis(duration, "time.after()"), false, nullptr);
}

// --- More of std in the interpreter: sockets, HTTP client, collections, encoders ---

void Interpreter::requireNetAllowed(const std::string& function) {
    const char* flag = std::getenv("STRATOS_NO_NET");
    if (flag && std::string(flag) == "1") {
        error(function + " is disabled: network access is turned off (STRATOS_NO_NET=1)");
    }
}

static std::unordered_map<std::string, std::any> textMapOf(const RuntimeValue& value) {
    if (auto* held = std::get_if<std::any>(&value.value)) {
        if (auto* map = std::any_cast<std::unordered_map<std::string, std::any>>(held)) return *map;
        if (auto* texts = std::any_cast<std::unordered_map<std::string, std::string>>(held)) {
            std::unordered_map<std::string, std::any> out;
            for (const auto& [key, text] : *texts) out[key] = text;
            return out;
        }
    }
    return {};
}

static std::string lowerCased(std::string text) {
    for (char& c : text) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return text;
}

static RuntimeValue byteArrayValue(const std::string& bytes) {
    return RuntimeValue(std::any(std::vector<uint8_t>(bytes.begin(), bytes.end())), "array<byte>");
}

// "host:port" split at the last colon; false if there is no port.
static bool splitHostPort(const std::string& address, std::string& host, int& port) {
    size_t colon = address.rfind(':');
    if (colon == std::string::npos || colon + 1 >= address.size()) return false;
    host = address.substr(0, colon);
    if (host.size() >= 2 && host.front() == '[' && host.back() == ']') host = host.substr(1, host.size() - 2);
    for (size_t i = colon + 1; i < address.size(); ++i) {
        if (!std::isdigit(static_cast<unsigned char>(address[i]))) return false;
    }
    port = std::stoi(address.substr(colon + 1));
    return port >= 0 && port <= 65535;
}

struct ParsedUrl {
    std::string scheme, host, path, query, fragment;
    int port = 0;
};
static bool parseUrlText(const std::string& text, ParsedUrl& url, std::string& problem) {
    size_t schemeEnd = text.find("://");
    if (schemeEnd == std::string::npos || schemeEnd == 0) {
        problem = "Invalid URL (no scheme): " + text;
        return false;
    }
    url.scheme = lowerCased(text.substr(0, schemeEnd));
    std::string rest = text.substr(schemeEnd + 3);
    size_t hash = rest.find('#');
    if (hash != std::string::npos) {
        url.fragment = rest.substr(hash + 1);
        rest = rest.substr(0, hash);
    }
    size_t question = rest.find('?');
    if (question != std::string::npos) {
        url.query = rest.substr(question + 1);
        rest = rest.substr(0, question);
    }
    size_t slash = rest.find('/');
    std::string authority = slash == std::string::npos ? rest : rest.substr(0, slash);
    url.path = slash == std::string::npos ? "/" : rest.substr(slash);
    size_t at = authority.rfind('@');
    if (at != std::string::npos) authority = authority.substr(at + 1);
    url.port = url.scheme == "http" || url.scheme == "ws" ? 80 : url.scheme == "https" || url.scheme == "wss" ? 443 : 0;
    std::string host;
    int port = 0;
    bool bracketed = !authority.empty() && authority.front() == '[';
    bool hasPort = bracketed ? authority.find("]:") != std::string::npos
                             : authority.find(':') != std::string::npos;
    if (hasPort) {
        if (!splitHostPort(authority, host, port)) {
            problem = "Invalid URL (bad port): " + text;
            return false;
        }
        url.host = host;
        url.port = port;
    } else {
        url.host = bracketed && authority.back() == ']' ? authority.substr(1, authority.size() - 2) : authority;
    }
    if (url.host.empty()) {
        problem = "Invalid URL (no host): " + text;
        return false;
    }
    return true;
}

static const char* httpReason(int status) {
    switch (status) {
        case 200: return "OK"; case 201: return "Created"; case 202: return "Accepted";
        case 204: return "No Content"; case 301: return "Moved Permanently"; case 302: return "Found";
        case 304: return "Not Modified"; case 400: return "Bad Request"; case 401: return "Unauthorized";
        case 403: return "Forbidden"; case 404: return "Not Found"; case 405: return "Method Not Allowed";
        case 409: return "Conflict"; case 422: return "Unprocessable Entity"; case 429: return "Too Many Requests";
        case 500: return "Internal Server Error"; case 502: return "Bad Gateway";
        case 503: return "Service Unavailable"; default: return status < 400 ? "OK" : "Error";
    }
}

static std::string trimmed(const std::string& text) {
    size_t start = text.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) return "";
    size_t end = text.find_last_not_of(" \t\r\n");
    return text.substr(start, end - start + 1);
}

// The head of an HTTP message: its first line and its headers. Returns the offset of
// the body, or npos if the head is incomplete.
static size_t parseHttpHead(const std::string& raw, std::string& firstLine,
                            std::vector<std::pair<std::string, std::string>>& headers) {
    size_t headEnd = raw.find("\r\n\r\n");
    size_t gap = 4;
    if (headEnd == std::string::npos) {
        headEnd = raw.find("\n\n");
        gap = 2;
    }
    if (headEnd == std::string::npos) return std::string::npos;
    std::istringstream lines(raw.substr(0, headEnd));
    std::string line;
    bool first = true;
    while (std::getline(lines, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (first) {
            firstLine = line;
            first = false;
            continue;
        }
        size_t colon = line.find(':');
        if (colon == std::string::npos) continue;
        headers.emplace_back(trimmed(line.substr(0, colon)), trimmed(line.substr(colon + 1)));
    }
    return headEnd + gap;
}

// A one-line CSV record split at `delimiter`, with RFC 4180 quoting.
static bool splitCsvRecords(const std::string& input, char delimiter, const std::string& comment, bool trimLeading,
                            bool lazyQuotes, std::vector<std::vector<std::string>>& records, std::string& problem) {
    std::vector<std::string> record;
    std::string field;
    bool inQuotes = false, fieldQuoted = false, any = false, lineStart = true;
    size_t line = 1;
    auto endField = [&]() {
        record.push_back(field);
        field.clear();
        fieldQuoted = false;
    };
    auto endRecord = [&]() {
        endField();
        records.push_back(record);
        record.clear();
        any = false;
    };
    for (size_t i = 0; i < input.size(); ++i) {
        char c = input[i];
        if (inQuotes) {
            if (c == '"') {
                if (i + 1 < input.size() && input[i + 1] == '"') { field += '"'; ++i; }
                else inQuotes = false;
            } else {
                if (c == '\n') line++;
                field += c;
            }
            continue;
        }
        if (lineStart && !comment.empty() && input.compare(i, comment.size(), comment) == 0) {
            while (i < input.size() && input[i] != '\n') ++i;
            line++;
            continue;
        }
        lineStart = false;
        if (c == '"' && field.empty() && !fieldQuoted) { inQuotes = true; fieldQuoted = true; any = true; }
        else if (c == '"' && !lazyQuotes) {
            problem = "line " + std::to_string(line) + ": a quote inside an unquoted field";
            return false;
        }
        else if (c == delimiter) { endField(); any = true; }
        else if (c == '\r' && i + 1 < input.size() && input[i + 1] == '\n') { /* the \n ends the record */ }
        else if (c == '\n') {
            if (any || !field.empty() || !record.empty()) endRecord();
            line++;
            lineStart = true;
        }
        else if (trimLeading && field.empty() && !fieldQuoted && (c == ' ' || c == '\t')) { /* skipped */ }
        else { field += c; any = true; }
    }
    if (inQuotes) {
        problem = "line " + std::to_string(line) + ": a quoted field is not closed";
        return false;
    }
    if (any || !field.empty() || !record.empty()) endRecord();
    return true;
}

static std::string joinCsvRecord(const std::vector<std::string>& fields, char delimiter) {
    std::string out;
    for (size_t i = 0; i < fields.size(); ++i) {
        if (i > 0) out += delimiter;
        const std::string& field = fields[i];
        bool quote = field.find(delimiter) != std::string::npos || field.find('"') != std::string::npos ||
                     field.find('\n') != std::string::npos || field.find('\r') != std::string::npos ||
                     (!field.empty() && (field.front() == ' ' || field.back() == ' '));
        if (!quote) { out += field; continue; }
        out += '"';
        for (char c : field) {
            if (c == '"') out += '"';
            out += c;
        }
        out += '"';
    }
    return out;
}

// Compact JSON text laid out with `indent` per level.
static std::string indentJson(const std::string& compact, const std::string& indent) {
    std::string out;
    int depth = 0;
    bool inString = false;
    auto newline = [&]() {
        out += '\n';
        for (int i = 0; i < depth; ++i) out += indent;
    };
    for (size_t i = 0; i < compact.size(); ++i) {
        char c = compact[i];
        if (inString) {
            out += c;
            if (c == '\\' && i + 1 < compact.size()) out += compact[++i];
            else if (c == '"') inString = false;
            continue;
        }
        if (c == '"') { inString = true; out += c; }
        else if (c == '{' || c == '[') {
            char close = c == '{' ? '}' : ']';
            size_t next = compact.find_first_not_of(' ', i + 1);
            if (next != std::string::npos && compact[next] == close) { out += c; out += close; i = next; continue; }
            out += c;
            depth++;
            newline();
        }
        else if (c == '}' || c == ']') { depth--; newline(); out += c; }
        else if (c == ',') { out += c; newline(); }
        else if (c == ':') { out += ": "; }
        else if (c == ' ') { /* the layout decides */ }
        else out += c;
    }
    return out;
}

// JSON text with // and /* */ comments and trailing commas removed, as asked.
static std::string relaxJson(const std::string& text, bool comments, bool trailingCommas) {
    std::string out;
    bool inString = false;
    for (size_t i = 0; i < text.size(); ++i) {
        char c = text[i];
        if (inString) {
            out += c;
            if (c == '\\' && i + 1 < text.size()) out += text[++i];
            else if (c == '"') inString = false;
            continue;
        }
        if (c == '"') { inString = true; out += c; continue; }
        if (comments && c == '/' && i + 1 < text.size() && text[i + 1] == '/') {
            while (i < text.size() && text[i] != '\n') ++i;
            out += '\n';
            continue;
        }
        if (comments && c == '/' && i + 1 < text.size() && text[i + 1] == '*') {
            size_t end = text.find("*/", i + 2);
            i = end == std::string::npos ? text.size() : end + 1;
            out += ' ';
            continue;
        }
        if (trailingCommas && c == ',') {
            size_t next = i + 1;
            while (next < text.size()) {
                if (std::isspace(static_cast<unsigned char>(text[next]))) { next++; continue; }
                if (comments && text.compare(next, 2, "//") == 0) {
                    while (next < text.size() && text[next] != '\n') next++;
                    continue;
                }
                if (comments && text.compare(next, 2, "/*") == 0) {
                    size_t end = text.find("*/", next + 2);
                    next = end == std::string::npos ? text.size() : end + 2;
                    continue;
                }
                break;
            }
            if (next < text.size() && (text[next] == '}' || text[next] == ']')) continue;
        }
        out += c;
    }
    return out;
}

#ifndef _WIN32
// An IPv4 address for `host` (a dotted address, "localhost", or a name to resolve).
bool Interpreter::resolveIPv4(const std::string& host, int port, void* out, std::string& problem) {
    auto* addr = static_cast<struct sockaddr_in*>(out);
    std::memset(addr, 0, sizeof(*addr));
    addr->sin_family = AF_INET;
    addr->sin_port = htons(static_cast<uint16_t>(port));
    if (host.empty() || host == "0.0.0.0") {
        addr->sin_addr.s_addr = INADDR_ANY;
        return true;
    }
    if (inet_pton(AF_INET, host.c_str(), &addr->sin_addr) == 1) return true;
    if (host == "localhost") {
        inet_pton(AF_INET, "127.0.0.1", &addr->sin_addr);
        return true;
    }
    struct addrinfo hints;
    std::memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    struct addrinfo* found = nullptr;
    int status = 0;
    runUnlocked([&]() { status = getaddrinfo(host.c_str(), nullptr, &hints, &found); });
    if (status != 0 || !found) {
        problem = "cannot resolve " + host + ": " + gai_strerror(status);
        return false;
    }
    addr->sin_addr = reinterpret_cast<struct sockaddr_in*>(found->ai_addr)->sin_addr;
    freeaddrinfo(found);
    return true;
}

// Waits until the socket can be read (or written), without holding the interpreter.
// False when `timeoutMs` (negative: no limit) passed first.
bool Interpreter::waitForSocket(int fd, bool forWrite, long long timeoutMs) {
    auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(timeoutMs);
    while (true) {
        if (shuttingDown && std::this_thread::get_id() != mainThreadId) throw GoroutineShutdown{};
        int slice = 20;
        if (timeoutMs >= 0) {
            auto left = std::chrono::duration_cast<std::chrono::milliseconds>(deadline - std::chrono::steady_clock::now()).count();
            if (left <= 0) return false;
            slice = static_cast<int>(std::min<long long>(left, 20));
        }
        struct pollfd pfd;
        pfd.fd = fd;
        pfd.events = forWrite ? POLLOUT : POLLIN;
        pfd.revents = 0;
        int ready = 0;
        runUnlocked([&]() { ready = poll(&pfd, 1, slice); });
        if (ready > 0) return true;
        if (ready < 0 && errno != EINTR) return true; // let the read or write report it
    }
}

static RuntimeValue makeSocketObject(const char* className, int fd, const std::string& addr, int port) {
    auto object = std::make_shared<ClassInstance>();
    object->className = className;
    object->fields["fd"] = RuntimeValue(fd);
    object->fields["addr"] = RuntimeValue(addr);
    object->fields["port"] = RuntimeValue(port);
    object->fields["__timeout"] = RuntimeValue(-1);
    return RuntimeValue(object);
}

static int socketOf(const std::shared_ptr<ClassInstance>& object) {
    auto fd = object->fields.find("fd");
    return fd != object->fields.end() && fd->second.type == "int" ? fd->second.asInt() : -1;
}

RuntimeValue Interpreter::openSocket(bool tcp, bool server, const std::string& host, int port, const std::string& what) {
    requireNetAllowed(what);
    struct sockaddr_in addr;
    std::string problem;
    if (port < 0 || port > 65535) return makeResult(false, RuntimeValue("port out of range: " + std::to_string(port)));
    if (!resolveIPv4(host, port, &addr, problem)) return makeResult(false, RuntimeValue(problem));
    int fd = socket(AF_INET, tcp ? SOCK_STREAM : SOCK_DGRAM, 0);
    if (fd < 0) return makeResult(false, RuntimeValue(std::string("cannot create a socket: ") + std::strerror(errno)));
    auto fail = [&](const std::string& action) {
        std::string message = action + " " + host + ":" + std::to_string(port) + ": " + std::strerror(errno);
        close(fd);
        return makeResult(false, RuntimeValue(message));
    };
    if (server) {
        int yes = 1;
        setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));
        if (bind(fd, reinterpret_cast<struct sockaddr*>(&addr), sizeof(addr)) < 0) return fail("cannot bind");
        if (tcp && ::listen(fd, 128) < 0) return fail("cannot listen on");
        socklen_t length = sizeof(addr);
        if (getsockname(fd, reinterpret_cast<struct sockaddr*>(&addr), &length) == 0) port = ntohs(addr.sin_port);
        return makeResult(true, makeSocketObject(tcp ? "Listener" : "UDPConn", fd, host, port));
    }
    if (tcp) {
        int status = 0, problemCode = 0;
        runUnlocked([&]() {
            status = connect(fd, reinterpret_cast<struct sockaddr*>(&addr), sizeof(addr));
            problemCode = errno;
        });
        errno = problemCode;
        if (status < 0) return fail("cannot connect to");
        return makeResult(true, makeSocketObject("Conn", fd, host, port));
    }
    return makeResult(true, makeSocketObject("UDPConn", fd, host, port));
}

static bool sendAll(int fd, const std::string& data) {
    size_t sent = 0;
    while (sent < data.size()) {
        ssize_t n = ::send(fd, data.data() + sent, data.size() - sent, MSG_NOSIGNAL);
        if (n < 0) {
            if (errno == EINTR) continue;
            return false;
        }
        sent += static_cast<size_t>(n);
    }
    return true;
}

// One HTTP/1.1 request over a new connection; the answer as a Response object.
RuntimeValue Interpreter::httpRequest(const std::string& method, const std::string& urlText, const std::string& body,
                                      const std::unordered_map<std::string, std::any>& headers, long long timeoutMs) {
    requireNetAllowed("http.Client");
    ParsedUrl url;
    std::string problem;
    if (!parseUrlText(urlText, url, problem)) error(problem);
    if (url.scheme != "http") {
        error("http.Client supports http:// URLs only (no TLS), not " + url.scheme + "://");
    }
    struct sockaddr_in addr;
    if (!resolveIPv4(url.host, url.port, &addr, problem)) error(problem);
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) error(std::string("cannot create a socket: ") + std::strerror(errno));
    struct Closer {
        int fd;
        ~Closer() { close(fd); }
    } closer{fd};
    int status = 0, problemCode = 0;
    runUnlocked([&]() {
        status = connect(fd, reinterpret_cast<struct sockaddr*>(&addr), sizeof(addr));
        problemCode = errno;
    });
    if (status < 0) {
        error("cannot connect to " + url.host + ":" + std::to_string(url.port) + ": " + std::strerror(problemCode));
    }

    std::string request = method + " " + url.path + (url.query.empty() ? "" : "?" + url.query) + " HTTP/1.1\r\n";
    request += "Host: " + url.host + (url.port == 80 ? "" : ":" + std::to_string(url.port)) + "\r\n";
    request += "Connection: close\r\n";
    bool hasLength = false;
    for (const auto& [name, value] : headers) {
        if (value.type() != typeid(std::string)) continue;
        std::string lower = lowerCased(name);
        if (lower == "host" || lower == "connection") continue;
        if (lower == "content-length") hasLength = true;
        request += name + ": " + std::any_cast<std::string>(value) + "\r\n";
    }
    if (!hasLength && (!body.empty() || method == "POST" || method == "PUT" || method == "PATCH")) {
        request += "Content-Length: " + std::to_string(body.size()) + "\r\n";
    }
    request += "\r\n" + body;
    if (!sendAll(fd, request)) error(std::string("cannot send the request: ") + std::strerror(errno));

    std::string raw;
    char buffer[8192];
    auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(timeoutMs);
    while (true) {
        long long left = -1;
        if (timeoutMs > 0) {
            left = std::chrono::duration_cast<std::chrono::milliseconds>(deadline - std::chrono::steady_clock::now()).count();
            if (left <= 0) error("the request to " + urlText + " timed out");
        }
        if (!waitForSocket(fd, false, left)) error("the request to " + urlText + " timed out");
        ssize_t n = recv(fd, buffer, sizeof(buffer), 0);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) break;
        raw.append(buffer, static_cast<size_t>(n));
    }

    std::string statusLine;
    std::vector<std::pair<std::string, std::string>> responseHeaders;
    size_t bodyAt = parseHttpHead(raw, statusLine, responseHeaders);
    int code = 0;
    {
        std::istringstream parts(statusLine);
        std::string version;
        parts >> version >> code;
        if (bodyAt == std::string::npos || version.rfind("HTTP/", 0) != 0 || code < 100) {
            error("the answer from " + urlText + " is not HTTP");
        }
    }
    std::string responseBody = raw.substr(bodyAt);
    std::unordered_map<std::string, std::any> headerMap;
    bool chunked = false;
    for (const auto& [name, value] : responseHeaders) {
        headerMap[name] = value;
        if (lowerCased(name) == "transfer-encoding" && lowerCased(value).find("chunked") != std::string::npos) chunked = true;
    }
    if (chunked) {
        std::string joined;
        size_t pos = 0;
        while (pos < responseBody.size()) {
            size_t lineEnd = responseBody.find("\r\n", pos);
            if (lineEnd == std::string::npos) break;
            size_t size = 0;
            try {
                size = std::stoul(responseBody.substr(pos, lineEnd - pos), nullptr, 16);
            } catch (...) {
                break;
            }
            if (size == 0) break;
            joined += responseBody.substr(lineEnd + 2, size);
            pos = lineEnd + 2 + size + 2;
        }
        responseBody = joined;
    }
    auto response = std::make_shared<ClassInstance>();
    response->className = "Response";
    response->fields["statusCode"] = RuntimeValue(code);
    response->fields["headers"] = RuntimeValue(std::any(headerMap), "map<string, string>");
    response->fields["body"] = RuntimeValue(responseBody);
    response->fields["written"] = RuntimeValue(true);
    return RuntimeValue(response);
}
#endif // !_WIN32

// A List, Set, Queue or Stack of std/collections: an object that holds its items.
static RuntimeValue makeCollection(const char* className, const std::vector<RuntimeValue>& items) {
    auto object = std::make_shared<ClassInstance>();
    object->className = className;
    object->fields["items"] = RuntimeValue(std::any(items), "array<any>");
    object->fields["__std"] = RuntimeValue(true);
    return RuntimeValue(object);
}

static std::vector<RuntimeValue>& collectionItems(const std::shared_ptr<ClassInstance>& object) {
    RuntimeValue& held = object->fields["items"];
    auto* anyPtr = std::get_if<std::any>(&held.value);
    auto* items = anyPtr ? std::any_cast<std::vector<RuntimeValue>>(anyPtr) : nullptr;
    if (!items) {
        // `items` was replaced by the program with a typed array: take it back as values
        std::vector<RuntimeValue> copy;
        Interpreter::elementsOf(held, copy);
        held = RuntimeValue(std::any(copy), "array<any>");
        items = std::any_cast<std::vector<RuntimeValue>>(std::get_if<std::any>(&held.value));
    }
    return *items;
}

bool Interpreter::callMoreStdModule(const std::string& module, const std::string& function,
                                    const std::vector<RuntimeValue>& args) {
    auto need = [&](size_t count) {
        if (args.size() < count) {
            error(module + "." + function + "() requires " + std::to_string(count) + " argument(s), got " +
                  std::to_string(args.size()));
        }
    };
    auto fail = [&](const std::string& message) {
        lastValue = makeResult(false, RuntimeValue(message));
        return true;
    };
    if (module == "collections") {
        const char* kind = function == "newList" || function == "listOf" ? "List"
                           : function == "newSet" || function == "setOf" ? "Set"
                           : function == "newQueue" ? "Queue" : function == "newStack" ? "Stack" : nullptr;
        if (!kind) return false;
        std::vector<RuntimeValue> items;
        if (function == "listOf" || function == "setOf") {
            need(1);
            std::vector<RuntimeValue> given;
            if (!arrayElements(args[0], given)) error("collections." + function + "() requires an array");
            for (const auto& item : given) {
                bool present = false;
                if (function == "setOf") {
                    for (const auto& kept : items) present = present || valuesEqual(kept, item);
                }
                if (!present) items.push_back(item);
            }
        }
        lastValue = makeCollection(kind, items);
        return true;
    }
    if (module == "concurrent" && function == "newAtomicInt") {
        auto atom = std::make_shared<ClassInstance>();
        atom->className = "AtomicInt";
        atom->fields["__value"] = args.empty() ? RuntimeValue(0) : args[0];
        lastValue = RuntimeValue(atom);
        return true;
    }
    if (module == "concurrent" && function == "select") {
        // Waits until one of the cases can go ahead, runs its handler and returns its
        // index. A receive case is ready when its channel holds a value (the handler
        // takes it with receive()); a send case sends its value.
        need(1);
        std::vector<RuntimeValue> cases;
        if (!arrayElements(args[0], cases) || cases.empty()) error("concurrent.select() requires an array of cases");
        auto fieldOf = [](const RuntimeValue& item, const char* name) -> RuntimeValue {
            if (item.type != "object") return RuntimeValue();
            auto found = item.asObject()->fields.find(name);
            return found == item.asObject()->fields.end() ? RuntimeValue() : found->second;
        };
        auto isSend = [&](const RuntimeValue& item) {
            RuntimeValue send = fieldOf(item, "send");
            return send.type == "bool" && send.asBool();
        };
        for (const auto& item : cases) {
            if (fieldOf(item, "channel").type != "object") error("concurrent.select(): every case needs a channel");
        }
        int chosen = -1;
        waitUntil([&]() {
            for (size_t i = 0; i < cases.size(); ++i) {
                auto channel = fieldOf(cases[i], "channel").asObject();
                if (isSend(cases[i]) ? !channelClosed(channel) : (!channelQueue(channel).empty() || channelClosed(channel))) {
                    chosen = static_cast<int>(i);
                    return true;
                }
            }
            return false;
        }, "concurrent.select()");
        const RuntimeValue& picked = cases[chosen];
        if (isSend(picked)) {
            RuntimeValue value = fieldOf(picked, "value");
            if (value.type == "object" && value.asObject()->className.rfind("Optional", 0) == 0) {
                value = value.asObject()->fields["value"];
            }
            channelSend(fieldOf(picked, "channel").asObject(), value);
        }
        RuntimeValue handler = fieldOf(picked, "handler");
        if (handler.type == "function") executeCallback(handler, {});
        lastValue = RuntimeValue(chosen);
        return true;
    }
    if (module == "json") {
        if (function == "newEncoder") {
            auto encoder = std::make_shared<ClassInstance>();
            encoder->className = "JsonEncoder";
            encoder->fields["indent"] = args.size() > 0 ? args[0] : RuntimeValue(std::string(""));
            encoder->fields["sortKeys"] = args.size() > 1 ? args[1] : RuntimeValue(true);
            lastValue = RuntimeValue(encoder);
            return true;
        }
        if (function == "newDecoder") {
            auto decoder = std::make_shared<ClassInstance>();
            decoder->className = "JsonDecoder";
            decoder->fields["allowComments"] = args.size() > 0 ? args[0] : RuntimeValue(false);
            decoder->fields["allowTrailingCommas"] = args.size() > 1 ? args[1] : RuntimeValue(false);
            lastValue = RuntimeValue(decoder);
            return true;
        }
        return false;
    }
    if (module == "csv" && (function == "newReader" || function == "newWriter")) {
        std::string delimiter = args.empty() ? "," : args[0].asString();
        if (delimiter.size() != 1) error("csv." + function + "() requires a delimiter of one character");
        auto object = std::make_shared<ClassInstance>();
        object->className = function == "newReader" ? "Reader" : "Writer";
        object->fields["delimiter"] = RuntimeValue(delimiter);
        if (function == "newReader") {
            object->fields["comment"] = RuntimeValue(std::string(""));
            object->fields["lazyQuotes"] = RuntimeValue(false);
            object->fields["trimLeadingSpace"] = RuntimeValue(false);
            object->fields["fieldsPerRecord"] = RuntimeValue(-1);
        } else {
            object->fields["useCRLF"] = RuntimeValue(false);
        }
        object->fields["__csv"] = RuntimeValue(true);
        lastValue = RuntimeValue(object);
        return true;
    }
    if (module == "crypto" && function == "newCipher") {
        need(3);
        std::string algorithm = lowerCased(args[0].asString());
        std::string key = bytesOf(args[1], "crypto.newCipher()");
        std::string iv = bytesOf(args[2], "crypto.newCipher()");
        if (algorithm == "aes" || algorithm == "aes-cbc") algorithm = "aes-" + std::to_string(key.size() * 8) + "-cbc";
        const EVP_CIPHER* cipher = EVP_get_cipherbyname(algorithm.c_str());
        if (!cipher) error("crypto.newCipher(): unknown algorithm '" + args[0].asString() + "' (for example aes-256-cbc)");
        if (static_cast<int>(key.size()) != EVP_CIPHER_key_length(cipher)) {
            error("crypto.newCipher(): " + algorithm + " needs a key of " + std::to_string(EVP_CIPHER_key_length(cipher)) +
                  " bytes, got " + std::to_string(key.size()));
        }
        if (static_cast<int>(iv.size()) != EVP_CIPHER_iv_length(cipher)) {
            error("crypto.newCipher(): " + algorithm + " needs an IV of " + std::to_string(EVP_CIPHER_iv_length(cipher)) +
                  " bytes, got " + std::to_string(iv.size()));
        }
        auto object = std::make_shared<ClassInstance>();
        object->className = "Cipher";
        object->fields["algorithm"] = RuntimeValue(algorithm);
        object->fields["__key"] = RuntimeValue(key);
        object->fields["__iv"] = RuntimeValue(iv);
        lastValue = RuntimeValue(object);
        return true;
    }
    if (module == "fs") {
        // C-style file calls on top of io.open: fopen gives a File (None if it cannot
        // be opened), fputs the number of bytes written or -1, fclose 0
        if (function == "fopen") {
            need(2);
            callStdModule("io", "open", args);
            auto result = lastValue.asObject();
            lastValue = result->fields["isOk"].asBool() ? result->fields["value"] : RuntimeValue(std::any(), "void");
            return true;
        }
        if (function == "fputs" || function == "fclose") {
            size_t at = function == "fputs" ? 1 : 0;
            need(at + 1);
            if (args[at].type != "object" || args[at].asObject()->className != "File") {
                lastValue = RuntimeValue(-1);
                return true;
            }
            if (function == "fclose") {
                callStdObjectMethod(args[at].asObject(), "close", {});
                lastValue = RuntimeValue(0);
                return true;
            }
            auto open = openFiles.find(args[at].asObject()->fields["handle"].asInt());
            if (open == openFiles.end()) {
                lastValue = RuntimeValue(-1);
                return true;
            }
            callStdObjectMethod(args[at].asObject(), "write", {args[0]});
            auto result = lastValue.asObject();
            lastValue = result->fields["isOk"].asBool() ? result->fields["value"] : RuntimeValue(-1);
            return true;
        }
        return false;
    }
    if (module == "io" && function == "printf") {
        // C-style: %d %i %f %g %e %s %c %x %o %% with flags, width and precision; each
        // takes the next argument. `{}` also takes one, printed as println would.
        need(1);
        std::string format = args[0].asString();
        std::string out;
        size_t next = 1;
        auto take = [&]() -> RuntimeValue {
            if (next >= args.size()) error("io.printf(): the format needs more arguments than were given");
            return args[next++];
        };
        for (size_t i = 0; i < format.size(); ++i) {
            char c = format[i];
            if (c == '{' && i + 1 < format.size() && format[i + 1] == '}') {
                out += stringify(take());
                ++i;
                continue;
            }
            if (c != '%') { out += c; continue; }
            if (i + 1 < format.size() && format[i + 1] == '%') { out += '%'; ++i; continue; }
            size_t end = i + 1;
            while (end < format.size() && std::strchr("-+ 0#", format[end])) end++;
            while (end < format.size() && std::isdigit(static_cast<unsigned char>(format[end]))) end++;
            if (end < format.size() && format[end] == '.') {
                end++;
                while (end < format.size() && std::isdigit(static_cast<unsigned char>(format[end]))) end++;
            }
            while (end < format.size() && (format[end] == 'l' || format[end] == 'h')) end++;
            if (end >= format.size()) error("io.printf(): incomplete format at the end of \"" + format + "\"");
            char kind = format[end];
            std::string spec;
            for (size_t k = i; k < end; ++k) {
                if (format[k] != 'l' && format[k] != 'h') spec += format[k];
            }
            char buffer[512];
            RuntimeValue value = take();
            auto number = [&]() -> double {
                if (value.type == "int") return value.asInt();
                if (value.type == "double") return value.asDouble();
                if (isWideInt(value)) return static_cast<double>(wideIntOf(value));
                if (value.type == "bool") return value.asBool() ? 1 : 0;
                if (value.type == "char") return static_cast<unsigned char>(value.asChar());
                error(std::string("io.printf(): %") + kind + " needs a number, got " + value.type);
                return 0;
            };
            if (kind == 'd' || kind == 'i' || kind == 'x' || kind == 'X' || kind == 'o' || kind == 'u') {
                long long whole = isWideInt(value) ? wideIntOf(value) : static_cast<long long>(number());
                spec += "ll";
                spec += kind;
                std::snprintf(buffer, sizeof(buffer), spec.c_str(), whole);
            } else if (kind == 'f' || kind == 'g' || kind == 'e' || kind == 'F' || kind == 'G' || kind == 'E') {
                spec += kind;
                std::snprintf(buffer, sizeof(buffer), spec.c_str(), number());
            } else if (kind == 's') {
                spec += kind;
                std::string text = stringify(value);
                std::snprintf(buffer, sizeof(buffer), spec.c_str(), text.c_str());
                if (text.size() >= sizeof(buffer)) { out += text; i = end; continue; }
            } else if (kind == 'c') {
                spec += kind;
                int code = value.type == "char" ? static_cast<unsigned char>(value.asChar()) : static_cast<int>(number());
                std::snprintf(buffer, sizeof(buffer), spec.c_str(), code);
            } else {
                error(std::string("io.printf(): unknown format %") + kind);
            }
            out += buffer;
            i = end;
        }
        std::cout << out;
        lastValue = RuntimeValue();
        return true;
    }
    if (module == "http") {
        if (function == "newClient") {
            auto client = std::make_shared<ClassInstance>();
            client->className = "Client";
            client->fields["timeout"] = args.empty() ? RuntimeValue(30000) : args[0];
            client->fields["headers"] = RuntimeValue(std::any(std::unordered_map<std::string, std::any>{}), "map<string, string>");
            lastValue = RuntimeValue(client);
            return true;
        }
        if (function == "parseURL") {
            need(1);
            ParsedUrl url;
            std::string problem;
            if (!parseUrlText(args[0].asString(), url, problem)) return fail(problem);
            auto object = std::make_shared<ClassInstance>();
            object->className = "URL";
            object->fields["scheme"] = RuntimeValue(url.scheme);
            object->fields["host"] = RuntimeValue(url.host);
            object->fields["port"] = RuntimeValue(url.port);
            object->fields["path"] = RuntimeValue(url.path);
            object->fields["query"] = RuntimeValue(url.query);
            object->fields["fragment"] = RuntimeValue(url.fragment);
            lastValue = makeResult(true, RuntimeValue(object));
            return true;
        }
        if (function == "parseRequest") {
            need(1);
            std::string raw = args[0].asString();
            if (raw.find("\r\n\r\n") == std::string::npos && raw.find("\n\n") == std::string::npos) raw += "\r\n\r\n";
            std::string requestLine;
            std::vector<std::pair<std::string, std::string>> headers;
            size_t bodyAt = parseHttpHead(raw, requestLine, headers);
            std::istringstream parts(requestLine);
            std::string method, target, version;
            parts >> method >> target >> version;
            if (bodyAt == std::string::npos || method.empty() || target.empty() || version.rfind("HTTP/", 0) != 0) {
                return fail("Not an HTTP request: " + requestLine);
            }
            auto request = std::make_shared<ClassInstance>();
            request->className = "Request";
            std::string path = target, query;
            size_t question = target.find('?');
            if (question != std::string::npos) {
                path = target.substr(0, question);
                query = target.substr(question + 1);
            }
            std::unordered_map<std::string, std::any> headerMap, queryMap;
            for (const auto& [name, value] : headers) headerMap[name] = value;
            std::istringstream pairs(query);
            std::string pair;
            while (std::getline(pairs, pair, '&')) {
                if (pair.empty()) continue;
                size_t equals = pair.find('=');
                queryMap[pair.substr(0, equals)] = equals == std::string::npos ? std::string("") : pair.substr(equals + 1);
            }
            request->fields["method"] = RuntimeValue(method);
            request->fields["url"] = RuntimeValue(target);
            request->fields["path"] = RuntimeValue(path);
            request->fields["query"] = RuntimeValue(query);
            request->fields["headers"] = RuntimeValue(std::any(headerMap), "map<string, string>");
            request->fields["queryParams"] = RuntimeValue(std::any(queryMap), "map<string, string>");
            request->fields["params"] = RuntimeValue(std::any(std::unordered_map<std::string, std::any>{}), "map<string, string>");
            request->fields["pathParams"] = request->fields["params"];
            request->fields["body"] = RuntimeValue(raw.substr(bodyAt));
            request->fields["remoteAddr"] = RuntimeValue(std::string(""));
            lastValue = makeResult(true, RuntimeValue(request));
            return true;
        }
        if (function == "buildResponse") {
            need(1);
            if (args[0].type != "object") error("http.buildResponse() requires a Response");
            auto response = args[0].asObject();
            int status = response->fields.count("statusCode") && response->fields["statusCode"].type == "int"
                             ? response->fields["statusCode"].asInt() : 200;
            std::string body = response->fields.count("body") ? stringify(response->fields["body"]) : "";
            std::string out = "HTTP/1.1 " + std::to_string(status) + " " + httpReason(status) + "\r\n";
            auto headers = textMapOf(response->fields["headers"]);
            std::vector<std::string> names;
            for (const auto& entry : headers) names.push_back(entry.first);
            std::sort(names.begin(), names.end());
            for (const auto& name : names) {
                if (lowerCased(name) == "content-length" || headers[name].type() != typeid(std::string)) continue;
                out += name + ": " + std::any_cast<std::string>(headers[name]) + "\r\n";
            }
            out += "Content-Length: " + std::to_string(body.size()) + "\r\n\r\n" + body;
            lastValue = RuntimeValue(out);
            return true;
        }
        return false;
    }
    if (module == "net") {
        if (function == "parseIP") {
            need(1);
            std::string text = args[0].asString();
#ifndef _WIN32
            unsigned char scratch[16];
            if (inet_pton(AF_INET, text.c_str(), scratch) != 1 && inet_pton(AF_INET6, text.c_str(), scratch) != 1) {
                return fail("Not an IP address: " + text);
            }
#endif
            auto ip = std::make_shared<ClassInstance>();
            ip->className = "IPAddr";
            ip->fields["ip"] = RuntimeValue(text);
            ip->fields["port"] = RuntimeValue(0);
            lastValue = makeResult(true, RuntimeValue(ip));
            return true;
        }
        static const std::unordered_set<std::string> networked = {
            "dial", "dialTCP", "listen", "listenTCP", "dialUDP", "listenUDP",
            "resolveTCPAddr", "resolveUDPAddr", "lookupHost", "lookupIP"};
        if (!networked.count(function)) return false;
        requireNetAllowed("net." + function);
#ifdef _WIN32
        return fail("net." + function + " is not available on Windows in this build");
#else
        if (function == "dialTCP" || function == "listenTCP" || function == "dialUDP" || function == "listenUDP") {
            need(2);
            lastValue = openSocket(function.find("TCP") != std::string::npos, function.rfind("listen", 0) == 0,
                                   args[0].asString(), args[1].asInt(), "net." + function);
            return true;
        }
        if (function == "dial" || function == "listen") {
            need(2);
            std::string network = lowerCased(args[0].asString());
            std::string host;
            int port = 0;
            if (!splitHostPort(args[1].asString(), host, port)) return fail("Address must be host:port, got " + args[1].asString());
            bool tcp = network == "tcp" || network == "tcp4";
            if (!tcp && network != "udp" && network != "udp4") return fail("Unknown network '" + args[0].asString() + "' (use tcp or udp)");
            lastValue = openSocket(tcp, function == "listen", host, port, "net." + function);
            return true;
        }
        need(1);
        std::string host = args[0].asString();
        int port = 0;
        if (function == "resolveTCPAddr" || function == "resolveUDPAddr") {
            std::string name;
            if (!splitHostPort(host, name, port)) return fail("Address must be host:port, got " + host);
            host = name;
        }
        if (host == "localhost" && function != "lookupHost" && function != "lookupIP") host = "127.0.0.1";
        struct addrinfo hints;
        std::memset(&hints, 0, sizeof(hints));
        hints.ai_socktype = SOCK_STREAM;
        struct addrinfo* found = nullptr;
        int status = 0;
        runUnlocked([&]() { status = getaddrinfo(host.c_str(), nullptr, &hints, &found); });
        if (status != 0 || !found) return fail("cannot resolve " + host + ": " + gai_strerror(status));
        std::vector<std::string> addresses;
        for (struct addrinfo* it = found; it; it = it->ai_next) {
            char text[INET6_ADDRSTRLEN] = {0};
            if (it->ai_family == AF_INET) {
                inet_ntop(AF_INET, &reinterpret_cast<struct sockaddr_in*>(it->ai_addr)->sin_addr, text, sizeof(text));
            } else if (it->ai_family == AF_INET6) {
                inet_ntop(AF_INET6, &reinterpret_cast<struct sockaddr_in6*>(it->ai_addr)->sin6_addr, text, sizeof(text));
            } else {
                continue;
            }
            if (std::find(addresses.begin(), addresses.end(), text) == addresses.end()) addresses.push_back(text);
        }
        freeaddrinfo(found);
        auto ipObject = [&](const std::string& address) {
            auto ip = std::make_shared<ClassInstance>();
            ip->className = "IPAddr";
            ip->fields["ip"] = RuntimeValue(address);
            ip->fields["port"] = RuntimeValue(port);
            return RuntimeValue(ip);
        };
        if (addresses.empty()) return fail("cannot resolve " + host);
        if (function == "lookupHost") {
            lastValue = makeResult(true, RuntimeValue(std::any(addresses), "array<string>"));
        } else if (function == "lookupIP") {
            std::vector<RuntimeValue> all;
            for (const auto& address : addresses) all.push_back(ipObject(address));
            lastValue = makeResult(true, makeArray(all, "array<any>"));
        } else {
            lastValue = makeResult(true, ipObject(addresses.front()));
        }
        return true;
#endif
    }
    return false;
}

extern std::string serializeRuntimeValue(const RuntimeValue& val);

bool Interpreter::callMoreStdObjectMethod(const std::shared_ptr<ClassInstance>& instance, const std::string& method,
                                          const std::vector<RuntimeValue>& args) {
    const std::string& cls = instance->className;
    auto need = [&](size_t count) {
        if (args.size() < count) error(cls + "." + method + "() requires " + std::to_string(count) + " argument(s)");
    };
    auto none = []() { return RuntimeValue(std::any(), "void"); };

    // --- std/collections ---
    if (instance->fields.count("__std") && (cls == "List" || cls == "Set" || cls == "Queue" || cls == "Stack")) {
        // The handlers may change the collection: work on a copy of the items where
        // a callback runs, and look the items up again afterwards
        auto items = [&]() -> std::vector<RuntimeValue>& { return collectionItems(instance); };
        auto indexOf = [&](const RuntimeValue& wanted) {
            auto& all = items();
            for (size_t i = 0; i < all.size(); ++i) {
                if (valuesEqual(all[i], wanted)) return static_cast<int>(i);
            }
            return -1;
        };
        auto callback = [&](size_t at = 0) -> const RuntimeValue& {
            need(at + 1);
            if (args[at].type != "function") error(cls + "." + method + "() requires a function");
            return args[at];
        };
        auto same = [&](const std::vector<RuntimeValue>& kept) { return makeCollection(cls.c_str(), kept); };

        if (method == "length" || method == "size") { lastValue = RuntimeValue(static_cast<int>(items().size())); return true; }
        if (method == "isEmpty") { lastValue = RuntimeValue(items().empty()); return true; }
        if (method == "clear") { items().clear(); lastValue = RuntimeValue(); return true; }
        if (method == "toArray") { lastValue = makeArray(items(), "array<any>"); return true; }
        if (method == "contains") { need(1); lastValue = RuntimeValue(indexOf(args[0]) >= 0); return true; }
        if (method == "forEach") {
            std::vector<RuntimeValue> snapshot = items();
            const RuntimeValue& action = callback();
            for (const auto& item : snapshot) executeCallback(action, {item});
            lastValue = RuntimeValue();
            return true;
        }
        if (cls == "List" || cls == "Set") {
            if (method == "map" || method == "filter") {
                std::vector<RuntimeValue> snapshot = items();
                const RuntimeValue& fn = callback();
                std::vector<RuntimeValue> out;
                for (const auto& item : snapshot) {
                    RuntimeValue result = executeCallback(fn, {item});
                    if (method == "filter") {
                        if (isTruthy(result)) out.push_back(item);
                        continue;
                    }
                    bool present = false;
                    if (cls == "Set") {
                        for (const auto& kept : out) present = present || valuesEqual(kept, result);
                    }
                    if (!present) out.push_back(result);
                }
                lastValue = same(out);
                return true;
            }
        }
        if (cls == "List") {
            auto at = [&](const RuntimeValue& index) {
                int i = index.asInt();
                if (i < 0 || i >= static_cast<int>(items().size())) {
                    error("List index out of range: " + std::to_string(i) + " (length " + std::to_string(items().size()) + ")");
                }
                return static_cast<size_t>(i);
            };
            if (method == "add" || method == "push") { need(1); items().push_back(args[0]); lastValue = RuntimeValue(); return true; }
            if (method == "get") { need(1); lastValue = items()[at(args[0])]; return true; }
            if (method == "set") { need(2); items()[at(args[0])] = args[1]; lastValue = RuntimeValue(); return true; }
            if (method == "remove") {
                need(1);
                size_t i = at(args[0]);
                lastValue = items()[i];
                items().erase(items().begin() + static_cast<long>(i));
                return true;
            }
            if (method == "indexOf") { need(1); lastValue = RuntimeValue(indexOf(args[0])); return true; }
            if (method == "first" || method == "last") {
                lastValue = items().empty() ? none() : makeOptional(true, method == "first" ? items().front() : items().back());
                return true;
            }
            if (method == "reduce") {
                need(2);
                std::vector<RuntimeValue> snapshot = items();
                RuntimeValue total = args[0];
                const RuntimeValue& fn = callback(1);
                for (const auto& item : snapshot) total = executeCallback(fn, {total, item});
                lastValue = total;
                return true;
            }
            if (method == "find" || method == "any" || method == "all") {
                std::vector<RuntimeValue> snapshot = items();
                const RuntimeValue& fn = callback();
                bool sawTrue = false, sawFalse = false;
                RuntimeValue found;
                for (const auto& item : snapshot) {
                    if (isTruthy(executeCallback(fn, {item}))) {
                        if (!sawTrue) found = item;
                        sawTrue = true;
                        if (method != "all") break;
                    } else {
                        sawFalse = true;
                        if (method == "all") break;
                    }
                }
                if (method == "find") lastValue = sawTrue ? makeOptional(true, found) : none();
                else if (method == "any") lastValue = RuntimeValue(sawTrue);
                else lastValue = RuntimeValue(!sawFalse);
                return true;
            }
            if (method == "sort") {
                // comparator(a, b): a negative number (or true) when a comes first
                std::vector<RuntimeValue> sorted = items();
                const RuntimeValue& fn = callback();
                std::stable_sort(sorted.begin(), sorted.end(), [&](const RuntimeValue& a, const RuntimeValue& b) {
                    RuntimeValue order = executeCallback(fn, {a, b});
                    if (order.type == "bool") return order.asBool();
                    if (order.type == "int") return order.asInt() < 0;
                    if (order.type == "double") return order.asDouble() < 0;
                    error("List.sort(): the comparator must return a number or a bool");
                    return false;
                });
                lastValue = same(sorted);
                return true;
            }
            return false;
        }
        if (cls == "Set") {
            if (method == "add") {
                need(1);
                bool isNew = indexOf(args[0]) < 0;
                if (isNew) items().push_back(args[0]);
                lastValue = RuntimeValue(isNew);
                return true;
            }
            if (method == "remove") {
                need(1);
                int i = indexOf(args[0]);
                if (i >= 0) items().erase(items().begin() + i);
                lastValue = RuntimeValue(i >= 0);
                return true;
            }
            if (method == "union" || method == "intersection" || method == "difference") {
                need(1);
                if (args[0].type != "object" || args[0].asObject()->className != "Set" || !args[0].asObject()->fields.count("__std")) {
                    error("Set." + method + "() requires a Set");
                }
                std::vector<RuntimeValue> other = collectionItems(args[0].asObject());
                auto inOther = [&](const RuntimeValue& item) {
                    for (const auto& candidate : other) {
                        if (valuesEqual(candidate, item)) return true;
                    }
                    return false;
                };
                std::vector<RuntimeValue> out;
                for (const auto& item : items()) {
                    if (method == "union" || (method == "intersection") == inOther(item)) out.push_back(item);
                }
                if (method == "union") {
                    for (const auto& item : other) {
                        if (indexOf(item) < 0) out.push_back(item);
                    }
                }
                lastValue = same(out);
                return true;
            }
            return false;
        }
        if (cls == "Queue") {
            if (method == "enqueue") { need(1); items().push_back(args[0]); lastValue = RuntimeValue(); return true; }
            if (method == "dequeue" || method == "peek") {
                if (items().empty()) { lastValue = none(); return true; }
                lastValue = makeOptional(true, items().front());
                if (method == "dequeue") items().erase(items().begin());
                return true;
            }
            return false;
        }
        if (method == "push") { need(1); items().push_back(args[0]); lastValue = RuntimeValue(); return true; }
        if (method == "pop" || method == "peek") {
            if (items().empty()) { lastValue = none(); return true; }
            lastValue = makeOptional(true, items().back());
            if (method == "pop") items().pop_back();
            return true;
        }
        return false;
    }

    // --- concurrent.AtomicInt: a method runs without another goroutine in between ---
    if (cls == "AtomicInt" && instance->fields.count("__value")) {
        RuntimeValue& held = instance->fields["__value"];
        if (method == "load") { lastValue = held; return true; }
        if (method == "store") { need(1); held = makeInteger(integerOf(args[0])); lastValue = RuntimeValue(); return true; }
        if (method == "add") {
            need(1);
            held = makeInteger(integerOf(held) + integerOf(args[0]));
            lastValue = held;
            return true;
        }
        if (method == "compareAndSwap") {
            need(2);
            bool same = integerOf(held) == integerOf(args[0]);
            if (same) held = makeInteger(integerOf(args[1]));
            lastValue = RuntimeValue(same);
            return true;
        }
        return false;
    }

    // --- concurrent.Future (made by concurrent.spawn) ---
    if (cls == "Future" && instance->fields.count("channel") && instance->fields.count("done")) {
        auto done = [&]() { return isTruthy(instance->fields["done"]); };
        auto result = [&]() -> RuntimeValue {
            RuntimeValue held = instance->fields["result"];
            if (held.type == "object" && held.asObject()->className.rfind("Optional", 0) == 0) {
                return held.asObject()->fields["value"];
            }
            return held.type == "object" ? held : makeResult(false, RuntimeValue(std::string("the task gave no result")));
        };
        if (method == "isDone") { lastValue = RuntimeValue(done()); return true; }
        if (method == "get") {
            waitUntil(done, "Future.get()");
            lastValue = result();
            return true;
        }
        if (method == "getWithTimeout") {
            need(1);
            long long limit = args[0].type == "object" && args[0].asObject()->fields.count("value")
                                  ? integerOf(args[0].asObject()->fields["value"]) : integerOf(args[0]);
            auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(limit);
            while (!done() && std::chrono::steady_clock::now() < deadline) sleepFor(1);
            lastValue = done() ? result() : makeResult(false, RuntimeValue(std::string("timeout")));
            return true;
        }
        if (method == "cancel") {
            // The task cannot be stopped; its result is dropped and the waiters are let go
            if (!done()) {
                instance->fields["result"] = makeOptional(true, makeResult(false, RuntimeValue(std::string("cancelled"))));
                instance->fields["done"] = RuntimeValue(true);
                instance->fields["__cancelled"] = RuntimeValue(true);
                interpreterChanged.notify_all();
            }
            lastValue = RuntimeValue();
            return true;
        }
        return false;
    }

    // --- json encoder / decoder ---
    if (cls == "JsonEncoder" && instance->fields.count("indent")) {
        if (method != "encode" && method != "encodeToFile") return false;
        need(method == "encode" ? 1 : 2);
        std::string text = serializeRuntimeValue(args[0]);
        std::string indent = stringify(instance->fields["indent"]);
        if (!indent.empty()) text = indentJson(text, indent);
        if (method == "encode") {
            lastValue = RuntimeValue(text);
            return true;
        }
        std::ofstream file(args[1].asString(), std::ios::binary | std::ios::trunc);
        if (!file.is_open()) {
            lastValue = makeResult(false, RuntimeValue("Failed to write file: " + args[1].asString()));
            return true;
        }
        file << text << "\n";
        lastValue = makeResult(true, RuntimeValue(true));
        return true;
    }
    if (cls == "JsonDecoder" && instance->fields.count("allowComments")) {
        if (method != "decode" && method != "decodeFromFile") return false;
        need(1);
        std::string text = args[0].asString();
        if (method == "decodeFromFile") {
            std::ifstream file(text, std::ios::binary);
            if (!file.is_open()) {
                lastValue = makeResult(false, RuntimeValue("Failed to open file: " + text));
                return true;
            }
            std::stringstream buffer;
            buffer << file.rdbuf();
            text = buffer.str();
        }
        text = relaxJson(text, isTruthy(instance->fields["allowComments"]), isTruthy(instance->fields["allowTrailingCommas"]));
        try {
            lastValue = makeResult(true, evaluateNativeCall("json", "jsonParse", {RuntimeValue(text)}));
        } catch (const std::exception& e) {
            std::string message = e.what();
            const std::string prefix = "Runtime error: ";
            while (message.rfind(prefix, 0) == 0) message = message.substr(prefix.size());
            lastValue = makeResult(false, RuntimeValue(message));
        }
        return true;
    }

    // --- csv reader / writer ---
    if (instance->fields.count("__csv") && (cls == "Reader" || cls == "Writer")) {
        std::string delimiterText = stringify(instance->fields["delimiter"]);
        if (delimiterText.size() != 1) error("csv: the delimiter must be one character");
        char delimiter = delimiterText[0];
        auto rowValue = [](const std::vector<std::string>& row) { return RuntimeValue(std::any(row), "array<string>"); };
        auto rowOf = [&](const RuntimeValue& value) {
            std::vector<RuntimeValue> cells;
            if (!arrayElements(value, cells)) error("csv: a record must be an array");
            std::vector<std::string> out;
            for (const auto& cell : cells) out.push_back(stringify(cell));
            return out;
        };
        if (cls == "Reader" && (method == "read" || method == "readRecord")) {
            need(1);
            std::vector<std::vector<std::string>> records;
            std::string problem;
            bool ok = splitCsvRecords(args[0].asString(), delimiter, stringify(instance->fields["comment"]),
                                      isTruthy(instance->fields["trimLeadingSpace"]),
                                      isTruthy(instance->fields["lazyQuotes"]), records, problem);
            // fieldsPerRecord: a count every record must have; 0 for "as many as the
            // first record"; negative for any number
            auto wanted = instance->fields.find("fieldsPerRecord");
            long long count = wanted != instance->fields.end() && wanted->second.type == "int" ? wanted->second.asInt() : -1;
            for (size_t i = 0; ok && count >= 0 && i < records.size(); ++i) {
                if (count == 0) count = static_cast<long long>(records[0].size());
                if (static_cast<long long>(records[i].size()) != count) {
                    ok = false;
                    problem = "record " + std::to_string(i + 1) + " has " + std::to_string(records[i].size()) +
                              " fields, expected " + std::to_string(count);
                }
            }
            if (!ok) {
                lastValue = makeResult(false, RuntimeValue(problem));
            } else if (method == "readRecord") {
                lastValue = makeResult(true, rowValue(records.empty() ? std::vector<std::string>{} : records.front()));
            } else {
                std::vector<RuntimeValue> rows;
                for (const auto& record : records) rows.push_back(rowValue(record));
                lastValue = makeResult(true, makeArray(rows, "array<any>"));
            }
            return true;
        }
        if (cls == "Writer" && (method == "write" || method == "writeRecord")) {
            need(1);
            std::string lineEnd = isTruthy(instance->fields["useCRLF"]) ? "\r\n" : "\n";
            if (method == "writeRecord") {
                lastValue = RuntimeValue(joinCsvRecord(rowOf(args[0]), delimiter));
                return true;
            }
            std::vector<RuntimeValue> rows;
            if (!arrayElements(args[0], rows)) error("csv.Writer.write() requires an array of records");
            std::string out;
            for (const auto& row : rows) out += joinCsvRecord(rowOf(row), delimiter) + lineEnd;
            lastValue = RuntimeValue(out);
            return true;
        }
        return false;
    }

    // --- crypto.Cipher ---
    if (cls == "Cipher" && instance->fields.count("__key")) {
        bool encrypt = method == "encrypt" || method == "encryptString";
        if (!encrypt && method != "decrypt" && method != "decryptString") return false;
        need(1);
        std::string input;
        if (method == "decryptString") {
            // the text encryptString gave: base64 of the ciphertext
            RuntimeValue decoded = evaluateNativeCall("base64", "decode", {args[0]});
            if (decoded.type == "object" && decoded.asObject()->fields.count("isOk")) {
                if (!decoded.asObject()->fields["isOk"].asBool()) error("Cipher.decryptString(): the text is not base64");
                decoded = decoded.asObject()->fields["value"];
            }
            input = bytesOf(decoded, "Cipher.decryptString()");
        } else {
            input = bytesOf(args[0], "Cipher." + method + "()");
        }
        const EVP_CIPHER* cipher = EVP_get_cipherbyname(instance->fields["algorithm"].asString().c_str());
        std::string key = instance->fields["__key"].asString();
        std::string iv = instance->fields["__iv"].asString();
        EVP_CIPHER_CTX* context = EVP_CIPHER_CTX_new();
        std::string output(input.size() + 64, '\0');
        int produced = 0, tail = 0;
        bool ok = cipher && context &&
                  EVP_CipherInit_ex(context, cipher, nullptr, reinterpret_cast<const unsigned char*>(key.data()),
                                    reinterpret_cast<const unsigned char*>(iv.data()), encrypt ? 1 : 0) == 1 &&
                  EVP_CipherUpdate(context, reinterpret_cast<unsigned char*>(output.data()), &produced,
                                   reinterpret_cast<const unsigned char*>(input.data()), static_cast<int>(input.size())) == 1 &&
                  EVP_CipherFinal_ex(context, reinterpret_cast<unsigned char*>(output.data()) + produced, &tail) == 1;
        if (context) EVP_CIPHER_CTX_free(context);
        if (!ok) error(encrypt ? "Cipher: encryption failed" : "Cipher: decryption failed (wrong key, IV or data)");
        output.resize(static_cast<size_t>(produced + tail));
        if (method == "encryptString") lastValue = evaluateNativeCall("base64", "encode", {byteArrayValue(output)});
        else if (method == "decryptString") lastValue = RuntimeValue(output);
        else lastValue = byteArrayValue(output);
        return true;
    }

    // --- net.IPAddr ---
    if (cls == "IPAddr" && instance->fields.count("ip")) {
        std::string ip = stringify(instance->fields["ip"]);
        bool v6 = ip.find(':') != std::string::npos;
        if (method == "isIPv4") lastValue = RuntimeValue(!v6);
        else if (method == "isIPv6") lastValue = RuntimeValue(v6);
        else if (method == "toString") {
            int port = instance->fields.count("port") && instance->fields["port"].type == "int" ? instance->fields["port"].asInt() : 0;
            lastValue = RuntimeValue(port == 0 ? ip : (v6 ? "[" + ip + "]" : ip) + ":" + std::to_string(port));
        }
        else return false;
        return true;
    }

    // --- http.Request extras, http.Client ---
    if (cls == "Request" && (method == "header" || method == "queryParam")) {
        need(1);
        std::string wanted = lowerCased(args[0].asString());
        auto map = textMapOf(instance->fields[method == "header" ? "headers" : "queryParams"]);
        lastValue = RuntimeValue(std::string(""));
        for (const auto& [name, value] : map) {
            bool matches = method == "header" ? lowerCased(name) == wanted : name == args[0].asString();
            if (matches && value.type() == typeid(std::string)) lastValue = RuntimeValue(std::any_cast<std::string>(value));
        }
        return true;
    }
#ifndef _WIN32
    if (cls == "Client" && instance->fields.count("timeout") && instance->fields.count("headers")) {
        static const char* const methods[] = {"GET", "POST", "PUT", "DELETE", "PATCH", "HEAD", "OPTIONS"};
        std::string verb, url, body;
        if (method == "get" || method == "delete") {
            need(1);
            verb = method == "get" ? "GET" : "DELETE";
            url = args[0].asString();
        } else if (method == "post" || method == "put") {
            need(2);
            verb = method == "post" ? "POST" : "PUT";
            url = args[0].asString();
            body = stringify(args[1]);
        } else if (method == "request") {
            need(2);
            if (args[0].type == "int" && args[0].asInt() >= 0 && args[0].asInt() < 7) verb = methods[args[0].asInt()];
            else if (args[0].type == "string") verb = args[0].asString();
            else error("Client.request() requires an HttpMethod");
            url = args[1].asString();
            if (args.size() > 2) body = stringify(args[2]);
        } else {
            return false;
        }
        requireNetAllowed("http.Client." + method);
        auto headers = textMapOf(instance->fields["headers"]);
        long long timeout = instance->fields["timeout"].type == "int" ? instance->fields["timeout"].asInt() : 30000;
        // The request runs as a task: the call returns a Future of the Response
        lastValue = spawnTask([this, verb, url, body, headers, timeout]() {
            return httpRequest(verb, url, body, headers, timeout);
        }, {});
        return true;
    }

    // --- net.Conn, net.Listener, net.UDPConn ---
    bool isSocket = instance->fields.count("__timeout") && instance->fields.count("fd");
    if (isSocket && (cls == "Conn" || cls == "Listener" || cls == "UDPConn")) {
        int fd = socketOf(instance);
        long long timeout = instance->fields["__timeout"].asInt();
        if (method == "close") {
            if (fd >= 0) close(fd);
            instance->fields["fd"] = RuntimeValue(-1);
            interpreterChanged.notify_all();
            lastValue = RuntimeValue();
            return true;
        }
        if (method == "setTimeout") {
            need(1);
            instance->fields["__timeout"] = RuntimeValue(args[0].asInt() <= 0 ? -1 : args[0].asInt());
            lastValue = RuntimeValue();
            return true;
        }
        auto closed = [&]() { return socketOf(instance) != fd || fd < 0; };
        if (cls == "Listener" && method == "accept") {
            if (fd < 0) { lastValue = makeResult(false, RuntimeValue(std::string("the listener is closed"))); return true; }
            if (!waitForSocket(fd, false, timeout) || closed()) {
                lastValue = makeResult(false, RuntimeValue(std::string(closed() ? "the listener is closed" : "accept timed out")));
                return true;
            }
            struct sockaddr_in peer;
            socklen_t length = sizeof(peer);
            int client = accept(fd, reinterpret_cast<struct sockaddr*>(&peer), &length);
            if (client < 0) {
                lastValue = makeResult(false, RuntimeValue(std::string("accept failed: ") + std::strerror(errno)));
                return true;
            }
            char text[INET_ADDRSTRLEN] = {0};
            inet_ntop(AF_INET, &peer.sin_addr, text, sizeof(text));
            lastValue = makeResult(true, makeSocketObject("Conn", client, text, ntohs(peer.sin_port)));
            return true;
        }
        if (cls == "Conn" && (method == "read" || method == "readString" || method == "readBytes")) {
            // read(buffer) fills the buffer and gives the count (0 at the end, -1 on an
            // error or a timeout); readString(max) and readBytes(max) give what arrived
            need(1);
            int capacity = method == "read" ? arraySize(args[0]) : args[0].asInt();
            if (capacity < 0) error("Conn." + method + "() requires " + (method == "read" ? "an array of bytes" : "a size"));
            std::string data(static_cast<size_t>(capacity), '\0');
            ssize_t got = -1;
            if (fd >= 0 && capacity > 0 && waitForSocket(fd, false, timeout) && !closed()) {
                do {
                    got = recv(fd, data.data(), data.size(), 0);
                } while (got < 0 && errno == EINTR);
            } else if (capacity == 0) {
                got = 0;
            }
            if (method == "read") {
                outArgument = byteArrayValue(data);
                lastValue = RuntimeValue(static_cast<int>(got));
            } else {
                data.resize(got > 0 ? static_cast<size_t>(got) : 0);
                lastValue = method == "readString" ? RuntimeValue(data) : byteArrayValue(data);
            }
            return true;
        }
        if (cls == "Conn" && (method == "write" || method == "writeString")) {
            need(1);
            std::string data = method == "write" ? bytesOf(args[0], "Conn.write()") : stringify(args[0]);
            bool ok = fd >= 0;
            if (ok) runUnlocked([&]() { ok = sendAll(fd, data); });
            lastValue = RuntimeValue(ok ? static_cast<int>(data.size()) : -1);
            return true;
        }
        if (cls == "UDPConn" && method == "writeTo") {
            need(3);
            std::string data = bytesOf(args[0], "UDPConn.writeTo()");
            struct sockaddr_in to;
            std::string problem;
            requireNetAllowed("net.UDPConn.writeTo");
            if (fd < 0 || !resolveIPv4(args[1].asString(), args[2].asInt(), &to, problem)) {
                lastValue = RuntimeValue(-1);
                return true;
            }
            ssize_t sent = sendto(fd, data.data(), data.size(), 0, reinterpret_cast<struct sockaddr*>(&to), sizeof(to));
            lastValue = RuntimeValue(static_cast<int>(sent));
            return true;
        }
        if (cls == "UDPConn" && method == "readFrom") {
            // Fills the buffer; gives Pair(count, "address:port" of the sender)
            need(1);
            int capacity = arraySize(args[0]);
            if (capacity < 0) error("UDPConn.readFrom() requires an array of bytes");
            std::string data(static_cast<size_t>(capacity), '\0');
            struct sockaddr_in from;
            socklen_t length = sizeof(from);
            std::memset(&from, 0, sizeof(from));
            ssize_t got = -1;
            if (fd >= 0 && waitForSocket(fd, false, timeout) && !closed()) {
                got = recvfrom(fd, data.data(), data.size(), 0, reinterpret_cast<struct sockaddr*>(&from), &length);
            }
            char text[INET_ADDRSTRLEN] = {0};
            inet_ntop(AF_INET, &from.sin_addr, text, sizeof(text));
            auto pair = std::make_shared<ClassInstance>();
            pair->className = "Pair";
            pair->fields["first"] = RuntimeValue(static_cast<int>(got));
            pair->fields["second"] = RuntimeValue(got < 0 ? std::string("") : std::string(text) + ":" + std::to_string(ntohs(from.sin_port)));
            outArgument = byteArrayValue(data);
            lastValue = RuntimeValue(pair);
            return true;
        }
        return false;
    }
#endif
    return false;
}

// Functions of std modules that the interpreter implements. Returns false for the rest.
bool Interpreter::callStdModule(const std::string& module, const std::string& function,
                                const std::vector<RuntimeValue>& args) {
    if (callMoreStdModule(module, function, args)) return true;
    auto need = [&](size_t count) {
        if (args.size() < count) {
            error(module + "." + function + "() requires " + std::to_string(count) + " argument(s), got " +
                  std::to_string(args.size()));
        }
    };
    if (module == "time") {
        if (function == "now") { lastValue = makeTimeValue(nowMillis()); return true; }
        if (function == "unix") { need(1); lastValue = makeTimeValue(integerOf(args[0]) * 1000); return true; }
        if (function == "fromMillis") { need(1); lastValue = makeTimeValue(integerOf(args[0])); return true; }
        if (function == "milliseconds") { need(1); lastValue = makeDurationValue(integerOf(args[0])); return true; }
        if (function == "seconds") { need(1); lastValue = makeDurationValue(integerOf(args[0]) * 1000); return true; }
        if (function == "minutes") { need(1); lastValue = makeDurationValue(integerOf(args[0]) * 60000); return true; }
        if (function == "hours") { need(1); lastValue = makeDurationValue(integerOf(args[0]) * 3600000); return true; }
        if (function == "days") { need(1); lastValue = makeDurationValue(integerOf(args[0]) * 86400000); return true; }
        if (function == "date" || function == "dateTime") {
            need(function == "date" ? 3 : 6);
            long long ms = daysFromCivil(args[0].asInt(), args[1].asInt(), args[2].asInt()) * 86400000LL;
            if (function == "dateTime") ms += args[3].asInt() * 3600000LL + args[4].asInt() * 60000LL + args[5].asInt() * 1000LL;
            lastValue = makeTimeValue(ms);
            return true;
        }
        if (function == "parse") {
            need(2);
            long long ms = 0;
            std::string problem;
            if (parseTime(args[0].asString(), args[1].asString(), ms, problem)) lastValue = makeResult(true, makeTimeValue(ms));
            else lastValue = makeResult(false, RuntimeValue(problem));
            return true;
        }
        if (function == "sleep") {
            need(1);
            long long ms = durationMillis(args[0], "time.sleep()");
            if (ms > 0) sleepFor(ms);
            lastValue = RuntimeValue();
            return true;
        }
        if (function == "sleepUntil") {
            need(1);
            if (args[0].type != "object") error("time.sleepUntil() requires a Time");
            long long ms = timeMillisOf(args[0].asObject()) - nowMillis();
            if (ms > 0) sleepFor(ms);
            lastValue = RuntimeValue();
            return true;
        }
        if (function == "after") { need(1); lastValue = timeAfter(args[0]); return true; }
        if (function == "newTimer" || function == "tick" || function == "newTicker") {
            need(1);
            bool repeat = function != "newTimer";
            auto owner = std::make_shared<ClassInstance>();
            owner->className = repeat ? "Ticker" : "Timer";
            owner->fields["__stopped"] = RuntimeValue(false);
            owner->fields["__generation"] = RuntimeValue(0);
            long long ms = durationMillis(args[0], "time." + function + "()");
            owner->fields[repeat ? "interval" : "duration"] = makeDurationValue(ms);
            owner->fields["channel"] = startTimer(ms, repeat, owner);
            lastValue = RuntimeValue(owner);
            return true;
        }
        return false;
    }
    if (module == "concurrent") {
        if (function == "go") {
            if (args.empty() || args[0].type != "function") error("concurrent.go() requires a function argument");
            if (!currentExecutingModule.empty()) {
                // Started by library code (a rate limiter's refill loop, a timeout watcher):
                // a background helper the program does not wait for when it ends
                RuntimeValue action = args[0];
                spawnTask([this, action]() { return executeCallback(action, {}); }, {action}, true);
            } else {
                spawnGoroutine(args[0]);
            }
            lastValue = RuntimeValue();
            return true;
        }
        if (function == "newWorkerPool" && args.size() >= 2 && args[0].type == "int" && args[1].type == "function") {
            lastValue = createWorkerPool(args[0].asInt(), args[1]);
            return true;
        }
        if (function == "pipeline" && args.size() >= 2) {
            std::vector<RuntimeValue> stages;
            if (arrayElements(args[1], stages) && !stages.empty()) {
                lastValue = createPipeline(args[0], stages);
                return true;
            }
            error("concurrent.pipeline() requires (channel input, array stages)");
        }
        if (function == "newSemaphore") {
            need(1);
            if (args[0].asInt() < 1) error("concurrent.newSemaphore() requires a capacity of at least 1");
            auto semaphore = std::make_shared<ClassInstance>();
            semaphore->className = "Semaphore";
            semaphore->fields["capacity"] = args[0];
            semaphore->fields["count"] = RuntimeValue(0);
            lastValue = RuntimeValue(semaphore);
            return true;
        }
        if (function == "newRWMutex") {
            auto lock = std::make_shared<ClassInstance>();
            lock->className = "RWMutex";
            lock->fields["readers"] = RuntimeValue(0);
            lock->fields["writer"] = RuntimeValue(false);
            lastValue = RuntimeValue(lock);
            return true;
        }
        if (function == "newOnce") {
            auto once = std::make_shared<ClassInstance>();
            once->className = "Once";
            once->fields["done"] = RuntimeValue(false);
            lastValue = RuntimeValue(once);
            return true;
        }
        if (function == "newBufferedChannel") {
            auto channel = std::make_shared<ClassInstance>();
            channel->className = "Channel";
            channel->fields["closed"] = RuntimeValue(false);
            channel->fields["__queue"] = RuntimeValue(std::any(std::vector<RuntimeValue>{}), "array<any>");
            lastValue = RuntimeValue(channel);
            return true;
        }
        if (function == "goWithArgs") {
            need(2);
            std::vector<RuntimeValue> callArgs;
            if (args[0].type != "function" || !arrayElements(args[1], callArgs)) {
                error("concurrent.goWithArgs() requires a function and an array of arguments");
            }
            RuntimeValue action = args[0];
            std::vector<RuntimeValue> keep = callArgs;
            keep.push_back(action);
            spawnTask([this, action, callArgs]() { return executeCallback(action, callArgs); }, keep);
            lastValue = RuntimeValue();
            return true;
        }
        if (function == "getThreadCount") {
            lastValue = RuntimeValue(static_cast<int>(managedThreads) + 1);
            return true;
        }
        return false;
    }
    if (module == "crypto") {
        // Incremental hashing: newHash("sha256").updateString("a").digestHex()
        if (function == "newHash" || function == "newHMAC") {
            need(function == "newHash" ? 1 : 2);
            std::string algorithm = args[0].asString();
            if (!EVP_get_digestbyname(algorithm.c_str())) {
                error("crypto." + function + "(): unknown hash algorithm '" + algorithm + "'");
            }
            auto hash = std::make_shared<ClassInstance>();
            hash->className = function == "newHash" ? "Hash" : "HMAC";
            hash->fields["algorithm"] = args[0];
            hash->fields["__data"] = RuntimeValue(std::string(""));
            if (function == "newHMAC") hash->fields["__key"] = RuntimeValue(bytesOf(args[1], "crypto.newHMAC()"));
            lastValue = RuntimeValue(hash);
            return true;
        }
        return false;
    }
    if (module == "io") {
        if (function == "open" || function == "create" || function == "tempFile") {
            need(1);
            std::string path = args[0].asString();
            std::string mode = function == "open" ? (args.size() > 1 ? args[1].asString() : "r") : "w+";
            if (function == "tempFile") {
                std::error_code problem;
                auto base = std::filesystem::temp_directory_path(problem);
                if (problem) { lastValue = makeResult(false, RuntimeValue("No temporary directory: " + problem.message())); return true; }
                std::random_device seed;
                path = (base / (path + "-" + std::to_string(seed()))).string();
            }
            std::ios::openmode flags = std::ios::binary;
            if (mode == "r") flags |= std::ios::in;
            else if (mode == "w") flags |= std::ios::out | std::ios::trunc;
            else if (mode == "a") flags |= std::ios::out | std::ios::app;
            else if (mode == "r+") flags |= std::ios::in | std::ios::out;
            else if (mode == "w+") flags |= std::ios::in | std::ios::out | std::ios::trunc;
            else if (mode == "a+") flags |= std::ios::in | std::ios::out | std::ios::app;
            else error("io.open(): unknown mode '" + mode + "' (use r, w, a, r+, w+ or a+)");
            auto stream = std::make_shared<std::fstream>(path, flags);
            if (!stream->is_open()) {
                lastValue = makeResult(false, RuntimeValue("Failed to open file: " + path));
                return true;
            }
            int handle = nextFileHandle++;
            openFiles[handle] = stream;
            auto file = std::make_shared<ClassInstance>();
            file->className = "File";
            file->fields["path"] = RuntimeValue(path);
            file->fields["handle"] = RuntimeValue(handle);
            file->fields["mode"] = RuntimeValue(mode);
            lastValue = makeResult(true, RuntimeValue(file));
            return true;
        }
        return false;
    }
    if (module == "os") {
        if (function == "signal") {
            need(2);
            const char* flag = std::getenv("STRATOS_NO_EXEC");
            if (flag && std::string(flag) == "1") {
                error("os.signal is disabled: process control is turned off (STRATOS_NO_EXEC=1)");
            }
            int sig = args[0].asInt();
            if (sig < 1 || sig > 64 || args[1].type != "function") error("os.signal() requires a signal number and a function");
            signalHandlers[sig] = args[1];
            if (std::signal(sig, noteSignal) == SIG_ERR) error("os.signal(): signal " + std::to_string(sig) + " cannot be handled");
            lastValue = RuntimeValue();
            return true;
        }
#ifndef _WIN32
        if (function == "spawn") {
            need(1);
            const char* flag = std::getenv("STRATOS_NO_EXEC");
            if (flag && std::string(flag) == "1") {
                error("os.spawn is disabled: running other programs is turned off (STRATOS_NO_EXEC=1)");
            }
            std::string command = args[0].asString();
            std::vector<RuntimeValue> given;
            if (args.size() > 1) arrayElements(args[1], given);
            std::vector<std::string> texts;
            for (const auto& item : given) texts.push_back(stringify(item));
            std::vector<char*> argv;
            argv.push_back(const_cast<char*>(command.c_str()));
            for (const auto& text : texts) argv.push_back(const_cast<char*>(text.c_str()));
            argv.push_back(nullptr);
            std::cout.flush();
            pid_t pid = fork();
            if (pid < 0) { lastValue = makeResult(false, RuntimeValue(std::string("could not start a process"))); return true; }
            if (pid == 0) {
                execvp(command.c_str(), argv.data());
                _exit(127);
            }
            auto process = std::make_shared<ClassInstance>();
            process->className = "Process";
            process->fields["pid"] = RuntimeValue(static_cast<int>(pid));
            process->fields["ppid"] = RuntimeValue(static_cast<int>(getpid()));
            process->fields["command"] = RuntimeValue(command);
            process->fields["args"] = args.size() > 1 ? args[1] : makeArray({}, "array<string>");
            lastValue = makeResult(true, RuntimeValue(process));
            return true;
        }
#endif
        return false;
    }
    return false;
}

extern std::string serializeJsonValue(const std::shared_ptr<ClassInstance>& jsonValue);

// Methods of the std classes above. Returns false for anything else.
bool Interpreter::callStdObjectMethod(const std::shared_ptr<ClassInstance>& instance, const std::string& method,
                                      const std::vector<RuntimeValue>& args) {
    if (callMoreStdObjectMethod(instance, method, args)) return true;
    const std::string& cls = instance->className;
    auto need = [&](size_t count) {
        if (args.size() < count) error(cls + "." + method + "() requires " + std::to_string(count) + " argument(s)");
    };
    if (cls == "Time" && (instance->fields.count("millis") || instance->fields.count("timestamp"))) {
        long long ms = timeMillisOf(instance);
        CivilTime t = civilFromMillis(ms);
        auto other = [&]() {
            need(1);
            if (args[0].type != "object" || args[0].asObject()->className != "Time") error("Time." + method + "() requires a Time");
            return timeMillisOf(args[0].asObject());
        };
        if (method == "year") lastValue = RuntimeValue(static_cast<int>(t.year));
        else if (method == "month") lastValue = RuntimeValue(t.month);
        else if (method == "day") lastValue = RuntimeValue(t.day);
        else if (method == "hour") lastValue = RuntimeValue(t.hour);
        else if (method == "minute") lastValue = RuntimeValue(t.minute);
        else if (method == "second") lastValue = RuntimeValue(t.second);
        else if (method == "millisecond") lastValue = RuntimeValue(t.millisecond);
        else if (method == "weekday") lastValue = RuntimeValue(t.weekday);
        else if (method == "unix") lastValue = makeInteger(ms >= 0 ? ms / 1000 : -((-ms + 999) / 1000));
        else if (method == "unixMillis") lastValue = makeInteger(ms);
        else if (method == "format") { need(1); lastValue = RuntimeValue(formatTime(ms, args[0].asString())); }
        else if (method == "toString") lastValue = RuntimeValue(formatTime(ms, "2006-01-02T15:04:05Z07:00"));
        else if (method == "add") { need(1); lastValue = makeTimeValue(ms + durationMillis(args[0], "Time.add()")); }
        else if (method == "sub") lastValue = makeDurationValue(ms - other());
        else if (method == "before") lastValue = RuntimeValue(ms < other());
        else if (method == "after") lastValue = RuntimeValue(ms > other());
        else if (method == "equals") lastValue = RuntimeValue(ms == other());
        else return false;
        return true;
    }
    if (cls == "Duration" && instance->fields.count("value")) {
        long long ms = integerOf(instance->fields["value"]);
        if (method == "getMilliseconds" || method == "milliseconds") lastValue = makeInteger(ms);
        else if (method == "getSeconds" || method == "seconds") lastValue = RuntimeValue(ms / 1000.0);
        else if (method == "getMinutes" || method == "minutes") lastValue = RuntimeValue(ms / 60000.0);
        else if (method == "getHours" || method == "hours") lastValue = RuntimeValue(ms / 3600000.0);
        else if (method == "add") { need(1); lastValue = makeDurationValue(ms + durationMillis(args[0], "Duration.add()")); }
        else if (method == "sub") { need(1); lastValue = makeDurationValue(ms - durationMillis(args[0], "Duration.sub()")); }
        else if (method == "toString") lastValue = RuntimeValue(std::to_string(ms) + "ms");
        else return false;
        return true;
    }
    if ((cls == "Timer" || cls == "Ticker") && instance->fields.count("__stopped")) {
        if (method == "stop") {
            instance->fields["__stopped"] = RuntimeValue(true);
            lastValue = RuntimeValue();
            return true;
        }
        if (method == "reset" && cls == "Timer") {
            need(1);
            long long ms = durationMillis(args[0], "Timer.reset()");
            instance->fields["__generation"] = RuntimeValue(instance->fields["__generation"].asInt() + 1);
            instance->fields["__stopped"] = RuntimeValue(false);
            instance->fields["duration"] = makeDurationValue(ms);
            instance->fields["channel"] = startTimer(ms, false, instance);
            lastValue = RuntimeValue();
            return true;
        }
        return false;
    }
    if ((cls == "Hash" || cls == "HMAC") && instance->fields.count("__data")) {
        if (method == "update" || method == "updateString") {
            need(1);
            instance->fields["__data"] = RuntimeValue(instance->fields["__data"].asString() +
                                                      bytesOf(args[0], cls + "." + method + "()"));
            lastValue = RuntimeValue(instance);
            return true;
        }
        if (method == "reset") {
            instance->fields["__data"] = RuntimeValue(std::string(""));
            lastValue = RuntimeValue(instance);
            return true;
        }
        if (method != "digest" && method != "digestHex" && method != "digestBase64") return false;
        const std::string data = instance->fields["__data"].asString();
        const EVP_MD* algorithm = EVP_get_digestbyname(instance->fields["algorithm"].asString().c_str());
        unsigned char out[EVP_MAX_MD_SIZE];
        unsigned int length = 0;
        bool ok;
        if (cls == "HMAC") {
            const std::string key = instance->fields["__key"].asString();
            ok = HMAC(algorithm, key.data(), static_cast<int>(key.size()),
                      reinterpret_cast<const unsigned char*>(data.data()), data.size(), out, &length) != nullptr;
        } else {
            ok = EVP_Digest(data.data(), data.size(), out, &length, algorithm, nullptr) == 1;
        }
        if (!ok) error(cls + "." + method + "() failed");
        if (method == "digest") {
            lastValue = RuntimeValue(std::any(std::vector<uint8_t>(out, out + length)), "array<byte>");
        } else if (method == "digestHex") {
            static const char* const digits = "0123456789abcdef";
            std::string hex;
            for (unsigned int i = 0; i < length; ++i) { hex += digits[out[i] >> 4]; hex += digits[out[i] & 15]; }
            lastValue = RuntimeValue(hex);
        } else {
            lastValue = evaluateNativeCall("base64", "encode",
                                           {RuntimeValue(std::any(std::vector<uint8_t>(out, out + length)), "array<byte>")});
        }
        return true;
    }
    if (cls == "Semaphore" && instance->fields.count("capacity")) {
        auto full = [instance]() { return instance->fields["count"].asInt() >= instance->fields["capacity"].asInt(); };
        if (method == "acquire") {
            waitUntil([&]() { return !full(); }, "Semaphore.acquire()");
            instance->fields["count"] = RuntimeValue(instance->fields["count"].asInt() + 1);
            lastValue = RuntimeValue();
        } else if (method == "tryAcquire") {
            bool free = !full();
            if (free) instance->fields["count"] = RuntimeValue(instance->fields["count"].asInt() + 1);
            lastValue = RuntimeValue(free);
        } else if (method == "release") {
            // Releasing a semaphore nobody holds leaves it full (std's RateLimiter refills this way)
            if (instance->fields["count"].asInt() > 0) {
                instance->fields["count"] = RuntimeValue(instance->fields["count"].asInt() - 1);
            }
            interpreterChanged.notify_all();
            lastValue = RuntimeValue();
        } else if (method == "available") {
            lastValue = RuntimeValue(instance->fields["capacity"].asInt() - instance->fields["count"].asInt());
        } else {
            return false;
        }
        return true;
    }
    if (cls == "RWMutex" && instance->fields.count("readers")) {
        if (method == "rLock") {
            waitUntil([&]() { return !instance->fields["writer"].asBool(); }, "RWMutex.rLock()");
            instance->fields["readers"] = RuntimeValue(instance->fields["readers"].asInt() + 1);
        } else if (method == "rUnlock") {
            if (instance->fields["readers"].asInt() <= 0) error("RWMutex.rUnlock() without a matching rLock()");
            instance->fields["readers"] = RuntimeValue(instance->fields["readers"].asInt() - 1);
            interpreterChanged.notify_all();
        } else if (method == "lock") {
            waitUntil([&]() { return !instance->fields["writer"].asBool() && instance->fields["readers"].asInt() == 0; },
                      "RWMutex.lock()");
            instance->fields["writer"] = RuntimeValue(true);
        } else if (method == "unlock") {
            instance->fields["writer"] = RuntimeValue(false);
            interpreterChanged.notify_all();
        } else {
            return false;
        }
        lastValue = RuntimeValue();
        return true;
    }
    if (cls == "Once" && instance->fields.count("done") && method == "do") {
        need(1);
        if (!instance->fields["done"].asBool()) {
            instance->fields["done"] = RuntimeValue(true);
            executeCallback(args[0], {});
        }
        lastValue = RuntimeValue();
        return true;
    }
    if (cls == "File" && instance->fields.count("handle") && instance->fields["handle"].type == "int") {
        auto open = openFiles.find(instance->fields["handle"].asInt());
        if (method == "close") {
            if (open != openFiles.end()) openFiles.erase(open);
            lastValue = RuntimeValue();
            return true;
        }
        if (method != "readAll" && method != "readLine" && method != "write" && method != "writeLine" &&
            method != "eof" && method != "flush") {
            return false;
        }
        if (open == openFiles.end()) error("File." + method + "(): the file is closed");
        std::fstream& stream = *open->second;
        if (method == "readAll") {
            std::stringstream buffer;
            buffer << stream.rdbuf();
            stream.clear();
            lastValue = RuntimeValue(buffer.str());
        } else if (method == "readLine") {
            // The next line without its line ending; None at the end of the file
            std::string line;
            if (std::getline(stream, line)) {
                if (!line.empty() && line.back() == '\r') line.pop_back();
                lastValue = RuntimeValue(line);
            } else {
                lastValue = RuntimeValue(std::any(), "void");
            }
        } else if (method == "eof") {
            lastValue = RuntimeValue(stream.peek() == std::char_traits<char>::eof());
            stream.clear();
        } else if (method == "flush") {
            stream.flush();
            lastValue = RuntimeValue();
        } else {
            need(1);
            std::string data = stringify(args[0]) + (method == "writeLine" ? "\n" : "");
            stream.clear();
            stream << data;
            stream.flush();
            if (stream.fail()) lastValue = makeResult(false, RuntimeValue("Failed to write to " + stringify(instance->fields["path"])));
            else lastValue = makeResult(true, RuntimeValue(static_cast<int>(data.size())));
        }
        return true;
    }
#ifndef _WIN32
    if (cls == "Process" && instance->fields.count("pid")) {
        pid_t pid = instance->fields["pid"].asInt();
        if (method == "wait") {
            int status = 0;
            pid_t waited = -1;
            runUnlocked([&]() { waited = waitpid(pid, &status, 0); });
            if (waited < 0) lastValue = RuntimeValue(-1);
            else if (WIFEXITED(status)) lastValue = RuntimeValue(WEXITSTATUS(status));
            else if (WIFSIGNALED(status)) lastValue = RuntimeValue(128 + WTERMSIG(status));
            else lastValue = RuntimeValue(-1);
            return true;
        }
        if (method == "kill") {
            int sig = args.empty() ? SIGTERM : args[0].asInt();
            if (::kill(pid, sig) == 0) lastValue = makeResult(true, RuntimeValue(true));
            else lastValue = makeResult(false, RuntimeValue(std::string("could not signal process ") + std::to_string(pid)));
            return true;
        }
        return false;
    }
#endif
    if (cls == "JsonValue" && instance->fields.count("type") && instance->fields["type"].type == "int") {
        int type = instance->fields["type"].asInt();
        auto items = [&]() {
            std::vector<RuntimeValue> out;
            auto held = instance->fields.find("arrayValue");
            if (held != instance->fields.end()) arrayElements(held->second, out);
            return out;
        };
        auto object = [&]() -> std::shared_ptr<ClassInstance> {
            auto held = instance->fields.find("objectValue");
            if (held == instance->fields.end() || held->second.type != "object") return nullptr;
            return held->second.asObject();
        };
        auto wrongType = [&](const char* wanted) {
            static const char* const names[] = {"null", "a boolean", "a number", "a string", "an array", "an object"};
            error(std::string("JsonValue.") + method + "(): the value is " + names[type < 0 || type > 5 ? 0 : type] +
                  ", not " + wanted);
        };
        if (method == "isNull") lastValue = RuntimeValue(type == 0);
        else if (method == "isBool") lastValue = RuntimeValue(type == 1);
        else if (method == "isNumber") lastValue = RuntimeValue(type == 2);
        else if (method == "isString") lastValue = RuntimeValue(type == 3);
        else if (method == "isArray") lastValue = RuntimeValue(type == 4);
        else if (method == "isObject") lastValue = RuntimeValue(type == 5);
        else if (method == "asBool") { if (type != 1) wrongType("a boolean"); lastValue = instance->fields["boolValue"]; }
        else if (method == "asNumber") { if (type != 2) wrongType("a number"); lastValue = instance->fields["numberValue"]; }
        else if (method == "asInt") {
            if (type != 2) wrongType("a number");
            lastValue = makeInteger(static_cast<long long>(instance->fields["numberValue"].asDouble()));
        }
        else if (method == "asString") { if (type != 3) wrongType("a string"); lastValue = instance->fields["stringValue"]; }
        else if (method == "asArray") { if (type != 4) wrongType("an array"); lastValue = makeArray(items(), "array<any>"); }
        else if (method == "asObject") {
            if (type != 5) wrongType("an object");
            std::unordered_map<std::string, std::any> map;
            if (auto fields = object()) {
                for (const auto& field : fields->fields) map[field.first] = runtimeValueToAny(field.second);
            }
            lastValue = RuntimeValue(std::any(map), "map<string,any>");
        }
        else if (method == "get" || method == "has") {
            need(1);
            auto fields = type == 5 ? object() : nullptr;
            auto found = fields ? fields->fields.find(stringify(args[0])) : decltype(fields->fields.end()){};
            bool present = fields && found != fields->fields.end();
            if (method == "has") lastValue = RuntimeValue(present);
            else lastValue = present ? makeOptional(true, found->second) : RuntimeValue(std::any(), "void");
        }
        else if (method == "getAt") {
            need(1);
            auto all = items();
            int index = args[0].asInt();
            lastValue = type == 4 && index >= 0 && index < static_cast<int>(all.size())
                            ? makeOptional(true, all[index]) : RuntimeValue(std::any(), "void");
        }
        else if (method == "keys") {
            std::vector<RuntimeValue> names;
            if (auto fields = type == 5 ? object() : nullptr) {
                for (const auto& field : fields->fields) names.push_back(RuntimeValue(field.first));
            }
            std::sort(names.begin(), names.end(), [](const RuntimeValue& a, const RuntimeValue& b) { return a.asString() < b.asString(); });
            lastValue = makeArray(names, "array<string>");
        }
        else if (method == "length") {
            auto fields = object();
            lastValue = RuntimeValue(type == 4 ? static_cast<int>(items().size()) : type == 5 && fields ? static_cast<int>(fields->fields.size()) : 0);
        }
        else if (method == "toString") lastValue = RuntimeValue(serializeJsonValue(instance));
        else return false;
        return true;
    }
    return false;
}

// A scope holding copies of every local visible now. `go worker(i, wg);` evaluates its
// call there, so the goroutine sees the values the arguments had when it was spawned.
std::shared_ptr<Interpreter::Environment> Interpreter::snapshotScope() {
    auto snapshot = std::make_shared<Environment>();
    snapshot->parent = globalEnv;
    for (auto env = currentEnv; env && env != globalEnv; env = env->parent) {
        for (const auto& variable : env->variables) {
            if (!snapshot->variables.count(variable.first)) {
                snapshot->variables.insert(variable);
            }
        }
    }
    return snapshot;
}

// End of the program: lets goroutines that can still run finish, stops the rest, and
// joins every thread.
void Interpreter::joinAllGoroutines() {
    if (holdsInterpreterLock()) {
        mainFinishing = true;
        try {
            waitUntil([&]() { return liveGoroutines == 0; }, "program exit");
        } catch (...) {
        }
        mainFinishing = false;
    }
    shuttingDown = true;
    interpreterChanged.notify_all();
    std::vector<std::thread> pending;
    pending.swap(goroutines);
    runUnlocked([&]() {
        for (auto& t : pending) {
            if (t.joinable()) t.join();
        }
    });
    shuttingDown = false;
    deadlockDetected = false;
    for (auto& [id, task] : tasks) reportLostFailure(*task);
}

RuntimeValue Interpreter::createWorkerPool(int numWorkers, const RuntimeValue& workerFunc) {
    // Create a worker pool object
    auto pool = std::make_shared<WorkerPool>();

    // Create the results channel
    auto resultsChannel = std::make_shared<ClassInstance>();
    resultsChannel->className = "Channel";
    resultsChannel->fields["closed"] = RuntimeValue(false);
    std::vector<RuntimeValue> emptyQueue;
    resultsChannel->fields["__queue"] = RuntimeValue(std::any(emptyQueue), "array<any>");
    resultsChannel->fields["__poolId"] = RuntimeValue(static_cast<int>(workerPools.size()));
    pool->resultsChannel = resultsChannel;

    // Extract the worker function closure
    auto* anyPtr = std::get_if<std::any>(&workerFunc.value);
    if (!anyPtr) {
        error("Worker function is not a valid closure");
        return RuntimeValue();
    }
    auto workerClosure = std::any_cast<std::shared_ptr<Closure>>(*anyPtr);

    // Spawn worker threads
    for (int i = 0; i < numWorkers; i++) {
        unmanagedThreads.fetch_add(1);
        pool->workers.emplace_back([this, pool, workerClosure]() {
            while (true) {
                RuntimeValue job;
                {
                    std::unique_lock<std::mutex> lock(pool->poolMutex);
                    pool->jobAvailable.wait(lock, [&pool]() {
                        return !pool->jobQueue.empty() || pool->closed;
                    });

                    if (pool->closed && pool->jobQueue.empty()) {
                        unmanagedThreads.fetch_sub(1);
                        return;
                    }

                    job = pool->jobQueue.front();
                    pool->jobQueue.pop();
                    pool->activeWorkers++;
                }

                // Run the worker function on the job and publish its result
                lockInterpreter();
                currentEnv = globalEnv;
                RuntimeValue result;
                try {
                    result = executeCallback(RuntimeValue(std::any(workerClosure), "function"), {job});
                } catch (std::exception& e) {
                    std::cerr << "Error in worker: " << e.what() << std::endl;
                } catch (...) {
                }
                {
                    std::lock_guard<std::mutex> lock(pool->poolMutex);
                    pool->activeWorkers--;
                    pool->jobDone.notify_all();
                }
                channelSend(pool->resultsChannel, result);
                currentEnv = globalEnv;
                lastValue = RuntimeValue();
                unlockInterpreter();
            }
        });
    }

    // Store the pool
    workerPools.push_back(pool);

    // Create and return a WorkerPool object
    auto poolObj = std::make_shared<ClassInstance>();
    poolObj->className = "WorkerPool";
    poolObj->fields["__poolId"] = RuntimeValue(static_cast<int>(workerPools.size() - 1));
    poolObj->fields["numWorkers"] = RuntimeValue(numWorkers);
    poolObj->fields["results"] = RuntimeValue(resultsChannel);

    return RuntimeValue(poolObj);
}

RuntimeValue Interpreter::createPipeline(const RuntimeValue& inputChannel, const std::vector<RuntimeValue>& stages) {
    if (stages.empty()) {
        error("Pipeline requires at least one stage");
        return RuntimeValue();
    }

    // Create intermediate channels for each stage
    std::vector<std::shared_ptr<ClassInstance>> channels;

    // First channel is the input
    auto inputObj = inputChannel.asObject();
    channels.push_back(inputObj);

    // Create intermediate and output channels
    for (size_t i = 0; i < stages.size(); i++) {
        auto channel = std::make_shared<ClassInstance>();
        channel->className = "Channel";
        channel->fields["closed"] = RuntimeValue(false);
        std::vector<RuntimeValue> emptyQueue;
        channel->fields["__queue"] = RuntimeValue(std::any(emptyQueue), "array<any>");
        channels.push_back(channel);
    }

    // Spawn a goroutine for each stage
    for (size_t i = 0; i < stages.size(); i++) {
        auto* anyPtr = std::get_if<std::any>(&stages[i].value);
        if (!anyPtr) continue;

        auto stageClosure = std::any_cast<std::shared_ptr<Closure>>(*anyPtr);
        auto inChannel = channels[i];
        auto outChannel = channels[i + 1];

        unmanagedThreads.fetch_add(1);
        goroutines.emplace_back([this, stageClosure, inChannel, outChannel]() {
            while (true) {
                lockInterpreter();
                currentEnv = globalEnv;
                auto& queue = channelQueue(inChannel);
                if (!queue.empty()) {
                    RuntimeValue value = queue.front();
                    queue.erase(queue.begin());
                    try {
                        RuntimeValue result = executeCallback(RuntimeValue(std::any(stageClosure), "function"), {value});
                        channelSend(outChannel, result);
                    } catch (std::exception& e) {
                        std::cerr << "Error in pipeline stage: " << e.what() << std::endl;
                    } catch (...) {
                    }
                    currentEnv = globalEnv;
                    lastValue = RuntimeValue();
                    unlockInterpreter();
                    continue;
                }
                // Input closed and empty (or the program is ending): close the output and stop
                if (channelClosed(inChannel) || shuttingDown) {
                    channelClose(outChannel);
                    unmanagedThreads.fetch_sub(1);
                    unlockInterpreter();
                    return;
                }
                unlockInterpreter();
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
            }
        });
    }

    // Return the output channel (last in the chain)
    return RuntimeValue(channels.back());
}

} // namespace stratos
