// Improved main.cpp with proper CLI handling
// Replace your current main.cpp with this version

#include <iostream>
#include <vector>
#ifndef _WIN32
#include <sys/wait.h>
#endif
#include <string>
#include <fstream>
#include <sstream>
#include <filesystem>
#include <chrono>
#include <optional>
#include <algorithm>
#include <cstdint>
#include <cstdlib>
#if defined(__APPLE__)
#include <mach-o/dyld.h>
#endif
#ifndef _WIN32
#include <unistd.h>
#endif
#ifdef _WIN32
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
// Undefine Windows macros that conflict with our code
#undef FALSE
#undef TRUE
#undef ERROR
#undef NONE
#undef THIS
#undef VOID
#undef OPTIONAL
#endif

#include "stratos/Lexer.h"
#include "stratos/Parser.h"
#include "stratos/AST.h"
#include "stratos/SemanticAnalyzer.h"
#include "stratos/IRGenerator.h"
#include "stratos/Optimizer.h"
#include "stratos/ProjectConfig.h"
#include "stratos/NativeRegistry.h"
#include "stratos/TypeSystem.h"
#include "stratos/AsyncRuntime.h"
#include "stratos/Interpreter.h"
#include "stratos/DependencyManager.h"
#include "stratos/LockFile.h"
#include "stratos/Formatter.h"
#include "stratos/DevToolsServer.h"
#include "stratos/Logger.h"
#include "stratos/MemoryProfiler.h"
#include "stratos/DebugEngine.h"
#include "stratos/NetworkMonitor.h"
#include "stratos/Profiler.h"
#include "stratos/DocExtractor.h"
#include "stratos/HTMLDocGenerator.h"
#include "stratos/MarkdownDocGenerator.h"
#include "stratos/JSONDocGenerator.h"
#include "stratos/RuntimeLinkConfig.h"
#include "stratos/STUILexer.h"
#include "stratos/STUIParser.h"
#include "stratos/STUITranspiler.h"
#include "stratos/STUIFormatter.h"
#include "stratos/WasmCompiler.h"
#include "stratos/HTMLGenerator.h"

using namespace stratos;
namespace fs = std::filesystem;

// ============================================================================
// HELPER FUNCTIONS
// ============================================================================

// Read version from .env file
std::string getVersion() {
    // Try to find .env file in executable directory or parent directories
    fs::path exePath = fs::path(fs::current_path());
    std::vector<fs::path> searchPaths = {
        exePath / ".env",
        exePath.parent_path() / ".env",
        exePath.parent_path().parent_path() / ".env",
        exePath.parent_path().parent_path().parent_path() / ".env",
        // Also check the build directory's parent (where .env is located)
        fs::path(__FILE__).parent_path().parent_path() / ".env"
    };

    for (const auto& envPath : searchPaths) {
        if (fs::exists(envPath)) {
            std::ifstream envFile(envPath);
            std::string line;
            while (std::getline(envFile, line)) {
                // Parse VERSION=x.y.z
                if (line.find("VERSION=") == 0) {
                    return line.substr(8); // Return everything after "VERSION="
                }
            }
        }
    }

    // Fallback version if .env not found
    return "0.1.0";
}

void printHelp() {
    std::string version = getVersion();
    std::cout << "Stratos Interpreter v" << version << "\n\n";
    std::cout << "Usage:\n";
    std::cout << "  stratos <file.st>              Build an executable from a single file and run it\n";
    std::cout << "  stratos compile <file.st>      Build an executable from a single file (output in build/)\n";
    std::cout << "  stratos compile <project_dir>  Build an executable from a project (output in build/)\n";
    std::cout << "                                 The executable bundles the sources with the interpreter;\n";
    std::cout << "                                 -o <path> names it, -r runs it\n";
    std::cout << "  stratos generate-ir <file.st>  Generate LLVM IR (.ll) file (output in build/)\n";
    std::cout << "  stratos generate-ir <proj_dir> Generate IR for project (output in build/)\n";
    std::cout << "  stratos run <file.st>          Execute a Stratos program directly\n";
    std::cout << "  stratos run <file.stui>        Execute a STUI declarative UI file\n";
    std::cout << "  stratos run                    Execute project (uses stratos.conf in current dir)\n";
    std::cout << "  stratos check <file.st>        Parse and analyze without code generation\n";
    std::cout << "  stratos check <file.stui>      Validate STUI syntax and components\n";
    std::cout << "  stratos check <directory>      Check all .st files in directory\n";
    std::cout << "  stratos fmt <file.st|.stui>     Format a Stratos source file\n";
    std::cout << "  stratos fmt <directory> --write Format all .st/.stui files in directory\n";
    std::cout << "  stratos build                  Build the project's executable (looks for stratos.conf)\n";
    std::cout << "  stratos build <project_dir>    Build the executable of the project in that directory\n";
    std::cout << "  stratos new <project-name>     Create a new Stratos project\n";
    std::cout << "  stratos get                    Fetch all dependencies from stratos.conf\n";
    std::cout << "  stratos get <url>              Fetch a dependency from URL\n";
    std::cout << "  stratos get --update           Update all dependencies and regenerate lock file\n";
    std::cout << "  stratos get --verify           Verify lock file matches installed dependencies\n";
    std::cout << "  stratos check <path> --syntax  Check the syntax only (no semantic analysis)\n";
    std::cout << "  stratos --features             What this build supports (gui, net), one per line\n";
    std::cout << "  stratos test [path]            Run every *_test.st file under the path (default: .)\n";
    std::cout << "  stratos test --verbose         ...and show the output of passing files too\n";
    std::cout << "  stratos doc generate           Generate documentation (uses stratos.conf)\n";
    std::cout << "  stratos doc generate -s <dir>  Generate docs from source directory\n";
    std::cout << "  stratos doc generate -f html   Generate HTML documentation\n";
    std::cout << "  stratos doc generate -f md     Generate Markdown documentation\n";
    std::cout << "  stratos doc generate -f json   Generate JSON documentation\n";
    std::cout << "  stratos compile --target wasm   Compile to WebAssembly (output in dist/)\n";
    std::cout << "  stratos compile -t wasm -v     Compile to WASM with verbose output\n";
    std::cout << "  stratos --help                 Show this help\n";
    std::cout << "  stratos --version              Show version\n\n";
    std::cout << "Compile targets:\n";
    std::cout << "  native            Default: compile to native binary\n";
    std::cout << "  wasm              WebAssembly (clang + wasm-ld)\n";
    std::cout << "  wasm-emscripten   WebAssembly via Emscripten\n\n";
    std::cout << "Dependency URL formats:\n";
    std::cout << "  github.com/user/repo@v1.0.0    GitHub with version tag\n";
    std::cout << "  github.com/user/repo@main      GitHub with branch\n";
    std::cout << "  github.com/user/repo@abc123    GitHub with commit hash\n";
    std::cout << "  https://github.com/user/repo   Full GitHub URL\n";
    std::cout << "  path:../local-lib              Local directory\n\n";
    std::cout << "Options:\n";
    std::cout << "  -o, --output <file>            Specify output file path\n";
    std::cout << "  -v, --verbose                  Enable verbose output\n";
    std::cout << "  -r, --run                      Execute program instead of compiling\n";
    std::cout << "  -O0                            No optimization (fast compile, large binary)\n";
    std::cout << "  -O1                            Basic optimization\n";
    std::cout << "  -O2                            Recommended optimization (default)\n";
    std::cout << "  -O3                            Aggressive optimization + native arch\n";
    std::cout << "  -Os                            Optimize for binary size\n";
    std::cout << "  -Oz                            Aggressively optimize for size\n";
    std::cout << "  --opt <level>                  Optimization level: 0, 1, 2, 3, s, z\n";
    std::cout << "  --devtools                     Enable DevTools server for debugging (use with run)\n";
    std::cout << "                                 Opens server on http://localhost:9222\n";
    std::cout << "                                 UI available at http://localhost:8080\n\n";
    std::cout << "Examples:\n";
    std::cout << "  stratos compile app.st -O3     Compile with aggressive optimization\n";
    std::cout << "  stratos compile app.st -Os     Compile optimized for small binary\n";
    std::cout << "  stratos compile app.st -v      Compile with verbose output\n";
    std::cout << "  stratos run --devtools app.st  Run with DevTools for real-time logging\n";
    std::cout << "  stratos run app.st             Run without DevTools\n";
}

void printVersion() {
    std::string version = getVersion();
    std::cout << "Stratos Interpreter v" << version << "\n";
    std::cout << "Tree-walking Interpreter\n";
    std::cout << "Built: " << __DATE__ << " " << __TIME__ << "\n";
}

// ============================================================================
// COMPILATION FUNCTIONS
// ============================================================================

struct CompileResult {
    bool success;
    std::string errorMessage;
    std::string outputFilePath;
    double compilationTime;  // in milliseconds
};

// Forward declarations
CompileResult compileFile(const std::string& path, const std::string& outputPath = "", bool verbose = false, bool run = false);
CompileResult compileMultipleFiles(const std::vector<std::string>& files, const std::string& outputPath, bool verbose, const std::string& projectRoot, MemoryModeConfig memConfig = {});
std::optional<std::string> resolveEntryPoint(const std::string& inputPath);

CompileResult compileFile(const std::string& path, const std::string& outputPath, bool verbose, bool run) {
    CompileResult result;
    auto start = std::chrono::high_resolution_clock::now();

    if (verbose) {
        if (run) {
            std::cout << "Executing: " << path << std::endl;
        } else {
            std::cout << "Compiling: " << path << std::endl;
        }
    }

    // Read source file
    std::ifstream file(path);
    if (!file.is_open()) {
        result.success = false;
        result.errorMessage = "Could not open file: " + path;
        return result;
    }

    std::stringstream buffer;
    buffer << file.rdbuf();
            std::string source = buffer.str();
    
            try {
                // Lexical Analysis
                Lexer lexer(source, path);
                std::vector<Token> tokens = lexer.scanTokens();
                if (verbose) std::cout << "  [Lexer]     OK (" << tokens.size() << " tokens)" << std::endl;
        // Parsing
        Parser parser(tokens);
        std::vector<std::unique_ptr<Stmt>> statements = parser.parse();
        if (parser.hadError()) {
            // Syntax errors were already printed; never run or compile a partial AST
            result.success = false;
            result.errorMessage = "Syntax errors found";
            return result;
        }
        if (verbose) std::cout << "  [Parser]    OK (" << statements.size() << " statements)" << std::endl;

        // Semantic Analysis
        SemanticAnalyzer analyzer;
        if (!analyzer.analyze(statements)) {
            result.success = false;
            result.errorMessage = "Semantic analysis failed";
            return result;
        }
        if (verbose) std::cout << "  [Semantics] OK" << std::endl;

        if (run) {
            // Execute directly with interpreter
            if (verbose) std::cout << "  [Executing...]" << std::endl;

            Interpreter interpreter;

            // Process all declarations first (transfers ownership to interpreter)
            interpreter.execute(std::move(statements));

            // Call main function if it exists
            try {
                std::vector<RuntimeValue> emptyArgs;
                interpreter.callFunction("main", emptyArgs);
                if (verbose) std::cout << "  [Execution] Complete" << std::endl;
            } catch (const ReturnException& e) {
                // Return from main() is normal - not an error
                if (verbose) std::cout << "  [Execution] Complete" << std::endl;
            } catch (const std::runtime_error& e) {
                // If main doesn't exist, that's okay - declarations were already executed
                std::string err = e.what();
                if (err.find("Undefined function: main") == std::string::npos) {
                    // Only throw if it's not a "main not found" error
                    throw std::runtime_error("Error executing main(): " + err);
                }
                if (verbose) std::cout << "  [Execution] Complete (no main function)" << std::endl;
            }

            // Cleanup after execution (run GC to detect cycles)
            interpreter.cleanup();

        } else {
            // Optimization
            Optimizer optimizer;
            optimizer.optimize(statements);
            if (verbose) std::cout << "  [Optimizer] Finished" << std::endl;

            // Code Generation
            std::string irPath = outputPath.empty() ? (path + ".ll") : outputPath;
            IRGenerator generator(irPath);
            generator.generate(statements);
            result.outputFilePath = irPath;
            if (verbose) std::cout << "  [CodeGen]   Generated " << irPath << std::endl;
        }

        result.success = true;

    } catch (const std::exception& e) {
        result.success = false;
        result.errorMessage = std::string(e.what());
    }

    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    result.compilationTime = duration.count();

    return result;
}

int handleGenerateIR(int argc, char* argv[]) {
    // Parse arguments
    std::string inputPath;
    std::string outputPath;
    bool verbose = false;

    int argStart = (std::string(argv[1]) == "generate-ir") ? 2 : 1;

    if (argc <= argStart) {
        std::cerr << "Error: No input file specified\n\n";
        printHelp();
        return 1;
    }

    inputPath = argv[argStart];

    // Parse options
    for (int i = argStart + 1; i < argc; i++) {
        std::string arg = argv[i];
        if (arg == "-o" || arg == "--output") {
            if (i + 1 < argc) {
                outputPath = argv[++i];
            }
        } else if (arg == "-v" || arg == "--verbose") {
            verbose = true;
        }
    }

    // Check if input is a file or directory
    if (fs::is_directory(inputPath)) {
        // Check if it's a project (has stratos.conf)
        fs::path projectPath = fs::path(inputPath);
        fs::path configPath = projectPath / "stratos.conf";
        bool isProject = fs::exists(configPath);

        // Create build folder in the project/directory
        fs::path buildDir = projectPath / "build";
        if (!fs::exists(buildDir)) {
            fs::create_directories(buildDir);
            if (verbose) std::cout << "Created build directory: " << buildDir << "\n";
        }

        if (isProject) {
            std::cout << "Generating IR for project in: " << inputPath << "\n" << std::endl;
        } else {
            std::cout << "Generating IR for all .st files in: " << inputPath << "\n" << std::endl;
        }

        int successCount = 0;
        int failCount = 0;

        for (const auto& entry : fs::directory_iterator(inputPath)) {
            if (entry.path().extension() == ".st") {
                // Place .ll files in build folder
                std::string llOutputPath;
                if (outputPath.empty()) {
                    llOutputPath = (buildDir / entry.path().stem()).string() + ".ll";
                } else {
                    llOutputPath = outputPath;
                }

                CompileResult result = compileFile(entry.path().string(), llOutputPath, verbose);

                if (result.success) {
                    successCount++;
                    if (!verbose) std::cout << ".";
                } else {
                    failCount++;
                    std::cerr << "\nError in " << entry.path().filename() << ": "
                              << result.errorMessage << std::endl;
                }
            }
        }

        if (!verbose) std::cout << "\n";
        std::cout << "\n==========================================\n";
        std::cout << "IR Generation Results: " << successCount << " succeeded, "
                  << failCount << " failed\n";
        std::cout << "Output directory: " << buildDir << "\n";
        std::cout << "==========================================\n";

        return (failCount > 0) ? 1 : 0;

    } else if (fs::is_regular_file(inputPath)) {
        // Compile single file
        // Create build folder in the same directory as the file
        fs::path filePath = fs::path(inputPath);
        fs::path fileDir = filePath.parent_path();
        if (fileDir.empty()) fileDir = fs::current_path();

        fs::path buildDir = fileDir / "build";
        if (!fs::exists(buildDir)) {
            fs::create_directories(buildDir);
            if (verbose) std::cout << "Created build directory: " << buildDir << "\n";
        }

        // Determine output path
        std::string llOutputPath;
        if (outputPath.empty()) {
            llOutputPath = (buildDir / filePath.stem()).string() + ".ll";
        } else {
            llOutputPath = outputPath;
        }

        CompileResult result = compileFile(inputPath, llOutputPath, verbose);

        if (result.success) {
            if (!verbose) {
                std::cout << "Successfully generated IR for " << inputPath << " in "
                          << result.compilationTime << "ms" << std::endl;
                std::cout << "Output: " << llOutputPath << std::endl;
            }
            return 0;
        } else {
            std::cerr << "IR generation failed: " << result.errorMessage << std::endl;
            return 1;
        }

    } else {
        std::cerr << "Error: Input path not found: " << inputPath << std::endl;
        return 1;
    }
}

// ============================================================================
// STUI FILE HANDLING
// ============================================================================

CompileResult compileSTUIFile(const std::string& path, bool verbose, bool run) {
    CompileResult result;
    auto start = std::chrono::high_resolution_clock::now();

    if (verbose) {
        std::cout << (run ? "Executing" : "Compiling") << " STUI: " << path << std::endl;
    }

    // Read source file
    std::ifstream file(path);
    if (!file.is_open()) {
        result.success = false;
        result.errorMessage = "Could not open file: " + path;
        return result;
    }

    // Derive project root from the .stui file path
    // If file is in src/, project root is grandparent; otherwise parent
    fs::path absPath = fs::absolute(path);
    fs::path stuiProjectRoot;
    if (absPath.parent_path().filename() == "src") {
        stuiProjectRoot = absPath.parent_path().parent_path();
    } else {
        stuiProjectRoot = absPath.parent_path();
    }

    // Also check for stratos.conf to find the proper project root
    fs::path configPath = stuiProjectRoot / "stratos.conf";
    if (!fs::exists(configPath)) {
        // Try parent directory
        fs::path parentConfig = stuiProjectRoot.parent_path() / "stratos.conf";
        if (fs::exists(parentConfig)) {
            stuiProjectRoot = stuiProjectRoot.parent_path();
        }
    }

    if (verbose) {
        std::cout << "  Project root: " << stuiProjectRoot << std::endl;
    }

    std::stringstream buffer;
    buffer << file.rdbuf();
    std::string source = buffer.str();

    try {
        // Phase 1: STUI Lexer
        stui::STUILexer stuiLexer(source, path);
        auto stuiTokens = stuiLexer.scanTokens();
        if (verbose) std::cout << "  [STUI Lexer]  OK (" << stuiTokens.size() << " tokens)" << std::endl;

        // Phase 2: STUI Parser
        stui::STUIParser stuiParser(stuiTokens, path);
        auto stuiFile = stuiParser.parse();
        if (verbose) std::cout << "  [STUI Parser] OK (" << stuiFile.components.size() << " components)" << std::endl;

        // Phase 3: Transpile STUI AST → Stratos AST
        stui::STUITranspiler transpiler;
        auto statements = transpiler.transpile(stuiFile);
        if (verbose) std::cout << "  [Transpiler]  OK (" << statements.size() << " statements)" << std::endl;

        // Phase 4: Feed into normal Stratos pipeline
        SemanticAnalyzer analyzer(stuiProjectRoot.string());
        if (!analyzer.analyze(statements)) {
            result.success = false;
            result.errorMessage = "Semantic analysis failed for transpiled STUI";
            return result;
        }
        if (verbose) std::cout << "  [Semantics]   OK" << std::endl;

        if (run) {
            Interpreter interpreter(stuiProjectRoot.string());
            interpreter.execute(std::move(statements));

            try {
                std::vector<RuntimeValue> emptyArgs;
                interpreter.callFunction("main", emptyArgs);
                if (verbose) std::cout << "  [Execution]   Complete" << std::endl;
            } catch (const ReturnException& e) {
                if (verbose) std::cout << "  [Execution]   Complete" << std::endl;
            } catch (const std::runtime_error& e) {
                std::string err = e.what();
                if (err.find("Undefined function: main") == std::string::npos) {
                    throw std::runtime_error("Error executing main(): " + err);
                }
                if (verbose) std::cout << "  [Execution]   Complete (no main function)" << std::endl;
            }

            interpreter.cleanup();
        } else {
            Optimizer optimizer;
            optimizer.optimize(statements);
            if (verbose) std::cout << "  [Optimizer]   Finished" << std::endl;

            std::string irPath = path + ".ll";
            IRGenerator generator(irPath);
            generator.generate(statements);
            result.outputFilePath = irPath;
            if (verbose) std::cout << "  [CodeGen]     Generated " << irPath << std::endl;
        }

        result.success = true;

    } catch (const stui::STUIParseError& e) {
        result.success = false;
        result.errorMessage = std::string("STUI Parse Error: ") + e.what();
    } catch (const std::exception& e) {
        result.success = false;
        result.errorMessage = std::string(e.what());
    }

    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    result.compilationTime = duration.count();

    return result;
}

int handleSTUI(int argc, char* argv[]) {
    std::string inputPath;
    bool verbose = false;
    bool run = false;

    // Determine context: "stratos run file.stui" vs "stratos compile file.stui" vs "stratos file.stui"
    std::string command = argv[1];
    int argStart;
    if (command == "run") {
        run = true;
        argStart = 2;
    } else if (command == "compile") {
        run = false;
        argStart = 2;
    } else if (command == "check") {
        // Check mode: parse only, no execution
        argStart = 2;
    } else {
        // Direct: stratos file.stui
        run = false;
        argStart = 1;
    }

    for (int i = argStart; i < argc; i++) {
        std::string arg = argv[i];
        if (arg == "-v" || arg == "--verbose") {
            verbose = true;
        } else if (arg == "--run" || arg == "-r") {
            run = true;
        } else if (inputPath.empty()) {
            inputPath = arg;
        }
    }

    if (inputPath.empty()) {
        std::cerr << "Error: No .stui file specified\n";
        return 1;
    }

    // Handle check command
    if (command == "check") {
        try {
            std::ifstream file(inputPath);
            if (!file.is_open()) {
                std::cerr << "Error: Could not open file: " << inputPath << "\n";
                return 1;
            }
            std::stringstream buffer;
            buffer << file.rdbuf();
            std::string source = buffer.str();

            stui::STUILexer lexer(source, inputPath);
            auto tokens = lexer.scanTokens();

            stui::STUIParser parser(tokens, inputPath);
            auto stuiFile = parser.parse();

            // The program the file stands for must pass the semantic checks too: a
            // handler that calls something std/gui does not have is found here
            // (not for a project built for the web: its handlers are for the browser)
            fs::path absolute = fs::absolute(inputPath);
            fs::path root = absolute.parent_path().filename() == "src" ? absolute.parent_path().parent_path()
                                                                       : absolute.parent_path();
            bool forWeb = false;
            {
                std::ifstream conf(root / "stratos.conf");
                std::string line;
                while (std::getline(conf, line)) {
                    size_t key = line.find("target");
                    size_t equals = line.find('=');
                    if (key != std::string::npos && equals != std::string::npos && key < equals &&
                        line.find("web", equals) != std::string::npos &&
                        line.find_first_not_of(" \t") == key) {
                        forWeb = true;
                    }
                }
            }
            if (!forWeb) {
                stui::STUITranspiler transpiler;
                auto statements = transpiler.transpile(stuiFile);
                SemanticAnalyzer analyzer(root.string());
                if (!analyzer.analyze(statements)) {
                    std::cerr << "Error: " << inputPath << " does not pass the semantic checks\n";
                    return 1;
                }
            }

            std::cout << "OK: " << inputPath << " (" << stuiFile.components.size() << " components)\n";
            for (const auto& comp : stuiFile.components) {
                std::cout << "  component " << comp.name;
                std::cout << " [" << comp.states.size() << " state, "
                          << comp.props.size() << " props";
                if (comp.viewRoot) std::cout << ", has view";
                std::cout << "]\n";
            }
            return 0;
        } catch (const stui::STUIParseError& e) {
            std::cerr << "Error: " << e.what() << "\n";
            return 1;
        }
    }

    auto result = compileSTUIFile(inputPath, verbose, run);
    if (!result.success) {
        std::cerr << "Error: " << result.errorMessage << "\n";
        return 1;
    }

    if (verbose) {
        std::cout << "Completed in " << result.compilationTime << "ms\n";
    }

    return 0;
}

// ============================================================================
// BUNDLES - stratos build / stratos compile
// ============================================================================
//
// Stratos has no native code generator that can compile real programs (the LLVM IR
// generator covers a small part of the language; `stratos generate-ir` still exposes
// it). `stratos build` and `stratos compile` therefore produce a *bundle*: a copy of
// this executable with the program's sources and the standard library appended. Run,
// the copy finds the bundle at its own end, unpacks it once into a cache directory and
// interprets the program. The result is one file that runs without Stratos installed
// (it needs the same shared libraries as `stratos` itself).
//
// Layout of the appended data:
//   payload:  entry path, then for each file its path and contents
//   trailer:  16 bytes of magic, 8 bytes payload size (little endian)

static const char kBundleMagic[16] = {'S', 'T', 'R', 'A', 'T', 'O', 'S', 'B', 'U', 'N', 'D', 'L', 'E', '0', '1', '\n'};

static std::string ownExecutablePath() {
#if defined(__linux__)
    char buffer[4096];
    ssize_t length = readlink("/proc/self/exe", buffer, sizeof(buffer) - 1);
    if (length > 0) return std::string(buffer, static_cast<size_t>(length));
#elif defined(__APPLE__)
    char buffer[4096];
    uint32_t size = sizeof(buffer);
    if (_NSGetExecutablePath(buffer, &size) == 0) return buffer;
#elif defined(_WIN32)
    char buffer[MAX_PATH];
    DWORD length = GetModuleFileNameA(NULL, buffer, MAX_PATH);
    if (length > 0) return std::string(buffer, length);
#endif
    return "";
}

static void putU32(std::string& out, uint32_t value) {
    for (int i = 0; i < 4; ++i) out += static_cast<char>((value >> (8 * i)) & 0xff);
}
static void putU64(std::string& out, uint64_t value) {
    for (int i = 0; i < 8; ++i) out += static_cast<char>((value >> (8 * i)) & 0xff);
}
static bool getU32(const std::string& in, size_t& pos, uint32_t& value) {
    if (pos + 4 > in.size()) return false;
    value = 0;
    for (int i = 0; i < 4; ++i) value |= static_cast<uint32_t>(static_cast<unsigned char>(in[pos + i])) << (8 * i);
    pos += 4;
    return true;
}
static bool getU64(const std::string& in, size_t& pos, uint64_t& value) {
    if (pos + 8 > in.size()) return false;
    value = 0;
    for (int i = 0; i < 8; ++i) value |= static_cast<uint64_t>(static_cast<unsigned char>(in[pos + i])) << (8 * i);
    pos += 8;
    return true;
}

// The size of the executable proper and, if a bundle is appended, its payload.
static bool readBundle(const std::string& exePath, std::string* payload, uint64_t* plainSize) {
    std::ifstream exe(exePath, std::ios::binary | std::ios::ate);
    if (!exe.is_open()) return false;
    uint64_t total = static_cast<uint64_t>(exe.tellg());
    if (plainSize) *plainSize = total;
    if (total < 24) return false;
    std::string trailer(24, '\0');
    exe.seekg(static_cast<std::streamoff>(total - 24));
    exe.read(trailer.data(), 24);
    if (!exe || trailer.compare(0, 16, std::string(kBundleMagic, 16)) != 0) return false;
    size_t pos = 16;
    uint64_t size = 0;
    getU64(trailer, pos, size);
    if (size > total - 24) return false;
    if (plainSize) *plainSize = total - 24 - size;
    if (payload) {
        payload->assign(static_cast<size_t>(size), '\0');
        exe.seekg(static_cast<std::streamoff>(total - 24 - size));
        exe.read(payload->data(), static_cast<std::streamsize>(size));
        if (!exe) return false;
    }
    return true;
}

static fs::path bundleCacheRoot() {
    if (const char* dir = std::getenv("STRATOS_BUNDLE_CACHE"); dir && *dir) return fs::path(dir);
#ifdef _WIN32
    if (const char* dir = std::getenv("LOCALAPPDATA"); dir && *dir) return fs::path(dir) / "stratos" / "bundles";
#else
    if (const char* dir = std::getenv("XDG_CACHE_HOME"); dir && *dir) return fs::path(dir) / "stratos" / "bundles";
    if (const char* dir = std::getenv("HOME"); dir && *dir) return fs::path(dir) / ".cache" / "stratos" / "bundles";
#endif
    return fs::temp_directory_path() / "stratos-bundles";
}

int handleRun(int argc, char* argv[]);
int handleCheck(int argc, char* argv[]);
int handleSTUI(int argc, char* argv[]);
std::optional<std::string> resolveEntryPoint(const std::string& inputPath);

// Runs the program appended to this executable. Every command-line argument belongs to
// the program (os.args()).
static int runBundle(const std::string& payload, int argc, char* argv[]) {
    // Unpack once per bundle: the directory is named after the payload's hash
    uint64_t hash = 1469598103934665603ULL;
    for (unsigned char c : payload) {
        hash ^= c;
        hash *= 1099511628211ULL;
    }
    std::ostringstream name;
    name << std::hex << hash << "-" << payload.size();
    std::error_code problem;
    fs::path root = bundleCacheRoot();
    fs::path home = root / name.str();

    size_t pos = 0;
    uint32_t entryLength = 0;
    if (!getU32(payload, pos, entryLength) || pos + entryLength > payload.size()) {
        std::cerr << "Error: this executable's program bundle is damaged\n";
        return 1;
    }
    std::string entry = payload.substr(pos, entryLength);
    pos += entryLength;

    if (!fs::exists(home / ".complete")) {
#ifdef _WIN32
        unsigned long pid = GetCurrentProcessId();
#else
        unsigned long pid = static_cast<unsigned long>(getpid());
#endif
        fs::path staging = root / (name.str() + ".tmp-" + std::to_string(pid));
        fs::remove_all(staging, problem);
        fs::create_directories(staging, problem);
        if (problem) {
            std::cerr << "Error: cannot unpack the program into " << staging.string() << ": " << problem.message()
                      << "\n       (set STRATOS_BUNDLE_CACHE to a writable directory)\n";
            return 1;
        }
        while (pos < payload.size()) {
            uint32_t pathLength = 0;
            uint64_t size = 0;
            if (!getU32(payload, pos, pathLength) || pos + pathLength > payload.size()) break;
            std::string relative = payload.substr(pos, pathLength);
            pos += pathLength;
            if (!getU64(payload, pos, size) || size > payload.size() - pos) {
                std::cerr << "Error: this executable's program bundle is damaged\n";
                return 1;
            }
            fs::path relativePath(relative);
            bool safe = !relative.empty() && relativePath.is_relative();
            for (const auto& part : relativePath) safe = safe && part != "..";
            if (!safe) {
                std::cerr << "Error: this executable's program bundle is damaged\n";
                return 1;
            }
            fs::path target = staging / relativePath;
            fs::create_directories(target.parent_path(), problem);
            std::ofstream file(target, std::ios::binary | std::ios::trunc);
            file.write(payload.data() + pos, static_cast<std::streamsize>(size));
            if (!file) {
                std::cerr << "Error: cannot write " << target.string() << "\n";
                return 1;
            }
            pos += static_cast<size_t>(size);
        }
        std::ofstream(staging / ".complete") << "ok\n";
        fs::rename(staging, home, problem);
        if (problem) {
            // Another start of the same program got there first: use its copy
            fs::remove_all(staging, problem);
            if (!fs::exists(home / ".complete")) {
                std::cerr << "Error: cannot unpack the program into " << home.string() << "\n";
                return 1;
            }
        }
    }

    std::string stdDir = (home / "std").string();
#ifdef _WIN32
    _putenv_s("STRATOS_STD", stdDir.c_str());
#else
    setenv("STRATOS_STD", stdDir.c_str(), 1);
#endif
    std::vector<std::string> programArgs;
    for (int i = 1; i < argc; ++i) programArgs.push_back(argv[i]);
    NativeRegistry::setProgramArgs(programArgs);

    std::vector<std::string> runArgs = {argv[0], "run", (home / entry).string()};
    std::vector<char*> runArgv;
    for (auto& arg : runArgs) runArgv.push_back(arg.data());
    return handleRun(static_cast<int>(runArgv.size()), runArgv.data());
}

// The std directory that this stratos uses, to copy into a bundle.
// The std directory, looked for where `stratos run` finds std modules, in that order:
// STRATOS_STD, beside the binary, in the project, then in and above the working directory.
static std::optional<fs::path> findStdDirectory(const fs::path& projectRoot) {
    std::vector<fs::path> candidates;
    if (const char* dir = std::getenv("STRATOS_STD"); dir && *dir) candidates.push_back(dir);
    std::string exe = ownExecutablePath();
    if (!exe.empty()) {
        fs::path binDir = fs::path(exe).parent_path();
        candidates.push_back(binDir.parent_path().parent_path() / "std");
        candidates.push_back(binDir.parent_path() / "lib" / "stratos" / "std");
        candidates.push_back(binDir.parent_path() / "share" / "stratos" / "std");
    }
    std::error_code ignored;
    fs::path here = fs::current_path(ignored);
    if (!projectRoot.empty()) candidates.push_back(projectRoot / "std");
    // As `run` looks for a module: the working directory and up to three levels above it
    fs::path level = here;
    for (int up = 0; up <= 3 && !level.empty(); ++up) {
        candidates.push_back(level / "std");
        if (up <= 1) candidates.push_back(level / "build" / "std");
        if (level == level.parent_path()) break;
        level = level.parent_path();
    }
    for (const auto& candidate : candidates) {
        if (fs::is_regular_file(candidate / "math" / "init.st") || fs::is_regular_file(candidate / "io" / "init.st")) {
            return candidate;
        }
    }
    return std::nullopt;
}

// Writes an executable that runs `inputPath` (a project directory or a .st file).
static int writeBundle(const std::string& inputPath, const std::string& requestedOutput, bool verbose,
                       std::string* writtenPath) {
    std::error_code problem;
    fs::path input = fs::absolute(inputPath).lexically_normal();
    if (input.filename().empty()) input = input.parent_path(); // "dir/" names dir
    bool isProject = fs::is_directory(input);
    if (isProject && !fs::exists(input / "stratos.conf")) {
        std::cerr << "Error: Directory provided but no stratos.conf found.\n";
        std::cerr << "Use 'stratos compile <file.st>' for single files or ensure stratos.conf exists for project compilation.\n";
        return 1;
    }
    if (!isProject && !fs::is_regular_file(input)) {
        std::cerr << "Error: Input path not found: " << inputPath << std::endl;
        return 1;
    }

    // What to run, and where the executable goes
    std::string name;
    fs::path sourceRoot;
    std::string entry;
    fs::path output;
    if (isProject) {
        auto configOpt = ProjectConfigParser::parse((input / "stratos.conf").string());
        if (!configOpt) {
            std::cerr << "Error: Failed to parse stratos.conf\n";
            return 1;
        }
        name = configOpt->name.empty() ? input.filename().string() : configOpt->name;
        sourceRoot = input;
        entry = "app";
        output = configOpt->output.empty() ? input / "build" / name : input / configOpt->output;
    } else {
        name = input.stem().string();
        sourceRoot = input.parent_path();
        entry = "app/" + input.filename().string();
        output = sourceRoot / "build" / name;
    }
    if (!requestedOutput.empty()) output = fs::absolute(requestedOutput);
    output = output.lexically_normal();
#ifdef _WIN32
    if (output.extension() != ".exe") output += ".exe";
#endif

    auto entryFile = resolveEntryPoint(input.string());
    if (!entryFile) {
        std::cerr << "Error: No entry point found (set build.entry in stratos.conf, or add src/main.st)\n";
        return 1;
    }
    if (fs::path(*entryFile).extension() == ".stui") {
        std::cerr << "Error: a .stui entry point is built with: stratos compile " << inputPath << " --target web\n";
        return 1;
    }

    // The standard library, found the way `run` finds it (the working directory counts, and
    // the check below runs from the project's directory): remembered for the module lookups
    auto stdDir = findStdDirectory(sourceRoot);
    if (!stdDir) {
        std::cerr << "Error: cannot find the standard library to put in the executable.\n";
        std::cerr << "       Set STRATOS_STD to the directory that holds math/, io/, strings/, ...\n";
        return 1;
    }

    if (stdDir && !std::getenv("STRATOS_STD")) {
        std::error_code absoluteProblem;
        fs::path absoluteStd = fs::absolute(*stdDir, absoluteProblem);
        if (!absoluteProblem) {
#ifdef _WIN32
            _putenv_s("STRATOS_STD", absoluteStd.string().c_str());
#else
            setenv("STRATOS_STD", absoluteStd.string().c_str(), 1);
#endif
        }
    }

    // The program must be valid: a bundle of a program that does not check is no use
    {
        std::vector<std::string> checkArgs = {"stratos", "check", *entryFile};
        std::vector<char*> checkArgv;
        for (auto& arg : checkArgs) checkArgv.push_back(arg.data());
        std::ostringstream quiet;
        std::streambuf* saved = std::cout.rdbuf(verbose ? std::cout.rdbuf() : quiet.rdbuf());
        // Modules of the program are looked up from the project's directory
        fs::path startedIn = fs::current_path(problem);
        fs::current_path(sourceRoot, problem);
        int status = handleCheck(static_cast<int>(checkArgv.size()), checkArgv.data());
        fs::current_path(startedIn, problem);
        std::cout.rdbuf(saved);
        if (status != 0) {
            std::cerr << "✗ Build failed: " << *entryFile << " does not pass 'stratos check'\n";
            return 1;
        }
    }

    // Collect the files: the whole project (a single file: the .st files beside it)
    const uint64_t kMaxBytes = 256ULL * 1024 * 1024;
    const size_t kMaxFiles = 20000;
    std::vector<std::pair<std::string, fs::path>> files;
    uint64_t totalBytes = 0;
    auto skipDirectory = [&](const fs::path& dir) {
        std::string leaf = dir.filename().string();
        return leaf == ".git" || leaf == "node_modules" || leaf == "dist" ||
               (leaf == "build" && dir.parent_path() == sourceRoot) ||
               fs::equivalent(dir, output.parent_path(), problem);
    };
    auto collect = [&](const fs::path& root, const std::string& prefix, bool onlySources) -> bool {
        for (auto it = fs::recursive_directory_iterator(root, fs::directory_options::skip_permission_denied, problem);
             it != fs::recursive_directory_iterator(); it.increment(problem)) {
            if (problem) break;
            if (it->is_directory(problem)) {
                if (it->is_symlink(problem) || skipDirectory(it->path())) it.disable_recursion_pending();
                continue;
            }
            if (!it->is_regular_file(problem) || it->is_symlink(problem)) continue;
            if (onlySources && it->path().extension() != ".st" && it->path().filename() != "stratos.conf" &&
                it->path().filename() != "NATIVE_IN_INTERPRETER") continue;
            if (fs::equivalent(it->path(), output, problem)) continue;
            totalBytes += it->file_size(problem);
            files.emplace_back(prefix + "/" + fs::relative(it->path(), root, problem).generic_string(), it->path());
            if (totalBytes > kMaxBytes || files.size() > kMaxFiles) return false;
        }
        return true;
    };
    bool fits = collect(*stdDir, "std", true) && collect(sourceRoot, "app", !isProject);
    if (!fits) {
        std::cerr << "Error: " << sourceRoot.string() << " holds too much to bundle (more than "
                  << kMaxFiles << " files or 256 MB).\n";
        if (!isProject) std::cerr << "       Put the program in its own directory, or make it a project (stratos new).\n";
        return 1;
    }
    std::sort(files.begin(), files.end());

    std::string payload;
    putU32(payload, static_cast<uint32_t>(entry.size()));
    payload += entry;
    for (const auto& [relative, path] : files) {
        std::ifstream file(path, std::ios::binary);
        if (!file.is_open()) {
            std::cerr << "Error: cannot read " << path.string() << "\n";
            return 1;
        }
        std::stringstream contents;
        contents << file.rdbuf();
        std::string data = contents.str();
        putU32(payload, static_cast<uint32_t>(relative.size()));
        payload += relative;
        putU64(payload, data.size());
        payload += data;
        if (verbose) std::cout << "  + " << relative << "\n";
    }

    // This executable (without a bundle of its own), then the payload and the trailer
    std::string exePath = ownExecutablePath();
    uint64_t plainSize = 0;
    if (exePath.empty()) {
        std::cerr << "Error: cannot locate the stratos executable to copy\n";
        return 1;
    }
    readBundle(exePath, nullptr, &plainSize);
    std::ifstream exe(exePath, std::ios::binary);
    if (!exe.is_open() || plainSize == 0) {
        std::cerr << "Error: cannot read " << exePath << "\n";
        return 1;
    }
    fs::create_directories(output.parent_path(), problem);
    fs::path staging = output;
    staging += ".tmp";
    {
        std::ofstream out(staging, std::ios::binary | std::ios::trunc);
        if (!out.is_open()) {
            std::cerr << "Error: cannot write " << staging.string() << "\n";
            return 1;
        }
        std::vector<char> buffer(1 << 16);
        uint64_t left = plainSize;
        while (left > 0 && exe) {
            exe.read(buffer.data(), static_cast<std::streamsize>(std::min<uint64_t>(left, buffer.size())));
            std::streamsize got = exe.gcount();
            if (got <= 0) break;
            out.write(buffer.data(), got);
            left -= static_cast<uint64_t>(got);
        }
        std::string trailer(kBundleMagic, 16);
        putU64(trailer, payload.size());
        out.write(payload.data(), static_cast<std::streamsize>(payload.size()));
        out.write(trailer.data(), static_cast<std::streamsize>(trailer.size()));
        out.flush();
        if (!out || left != 0) {
            std::cerr << "Error: cannot write " << staging.string() << "\n";
            fs::remove(staging, problem);
            return 1;
        }
    }
    fs::permissions(staging, fs::perms::owner_all | fs::perms::group_read | fs::perms::group_exec |
                                 fs::perms::others_read | fs::perms::others_exec, problem);
    fs::rename(staging, output, problem);
    if (problem) {
        std::cerr << "Error: cannot write " << output.string() << ": " << problem.message() << "\n";
        fs::remove(staging, problem);
        return 1;
    }
    if (writtenPath) *writtenPath = output.string();
    std::cout << "✓ Built " << output.string() << " (" << files.size() << " files bundled with the interpreter)\n";
    return 0;
}

int handleCompile(int argc, char* argv[]) {
    // Parse arguments
    std::string inputPath;
    std::string outputPath;
    bool verbose = false;
    bool runBinary = false;
    std::string targetStr = "native"; // "native", "wasm", "wasm-emscripten"
    OptimizationLevel optLevel = OptimizationLevel::O2; // Default to -O2

    std::string command = argv[1];
    int argStart = (command == "compile") ? 2 : 1;

    // Auto-run if not explicitly "compile" command (e.g. stratos file.st)
    if (command != "compile") {
        runBinary = true;
    }

    // Parse all arguments — flags can appear before or after input path
    for (int i = argStart; i < argc; i++) {
        std::string arg = argv[i];
        if (arg == "-o" || arg == "--output") {
            if (i + 1 < argc) {
                outputPath = argv[++i];
            }
        } else if (arg == "-v" || arg == "--verbose") {
            verbose = true;
        } else if (arg == "-r" || arg == "--run") {
            runBinary = true;
        } else if (arg == "--target" || arg == "-t") {
            if (i + 1 < argc) {
                targetStr = argv[++i];
                if (targetStr != "native" && targetStr != "wasm" && targetStr != "wasm-emscripten" && targetStr != "web") {
                    std::cerr << "Error: Invalid target: " << targetStr << std::endl;
                    std::cerr << "Valid targets: native, wasm, wasm-emscripten, web" << std::endl;
                    return 1;
                }
            }
        }
        // Optimization flags
        else if (arg == "-O0") {
            optLevel = OptimizationLevel::O0;
        } else if (arg == "-O1") {
            optLevel = OptimizationLevel::O1;
        } else if (arg == "-O2") {
            optLevel = OptimizationLevel::O2;
        } else if (arg == "-O3") {
            optLevel = OptimizationLevel::O3;
        } else if (arg == "-Os") {
            optLevel = OptimizationLevel::Os;
        } else if (arg == "-Oz") {
            optLevel = OptimizationLevel::Oz;
        } else if (arg == "--opt") {
            if (i + 1 < argc) {
                std::string level = argv[++i];
                if (level == "0") optLevel = OptimizationLevel::O0;
                else if (level == "1") optLevel = OptimizationLevel::O1;
                else if (level == "2") optLevel = OptimizationLevel::O2;
                else if (level == "3") optLevel = OptimizationLevel::O3;
                else if (level == "s") optLevel = OptimizationLevel::Os;
                else if (level == "z") optLevel = OptimizationLevel::Oz;
                else {
                    std::cerr << "Error: Invalid optimization level: " << level << std::endl;
                    std::cerr << "Valid levels: 0, 1, 2, 3, s, z" << std::endl;
                    return 1;
                }
            }
        } else if (inputPath.empty() && arg[0] != '-') {
            inputPath = arg;
        }
    }

    if (inputPath.empty()) {
        std::cerr << "Error: No input file specified\n\n";
        printHelp();
        return 1;
    }

    // Handle WASM target
    if (targetStr == "wasm" || targetStr == "wasm-emscripten") {
        bool useEmscripten = (targetStr == "wasm-emscripten");
        CompileTarget wasmTarget = useEmscripten ? CompileTarget::WASM_EMSCRIPTEN : CompileTarget::WASM;

        std::cout << "Compiling to WebAssembly (" << targetStr << ")...\n";

        // Resolve input path
        std::string resolvedPath;
        if (fs::is_directory(inputPath)) {
            auto resolved = resolveEntryPoint(inputPath);
            if (!resolved) {
                std::cerr << "Error: Could not find entry point in: " << inputPath << "\n";
                return 1;
            }
            resolvedPath = *resolved;
        } else {
            resolvedPath = inputPath;
        }

        // Read and compile source to IR
        std::ifstream file(resolvedPath);
        if (!file.is_open()) {
            std::cerr << "Error: Could not open file: " << resolvedPath << "\n";
            return 1;
        }

        std::stringstream buffer;
        buffer << file.rdbuf();
        std::string source = buffer.str();

        try {
            Lexer lexer(source, resolvedPath);
            auto tokens = lexer.scanTokens();
            if (verbose) std::cout << "  [Lexer]      OK (" << tokens.size() << " tokens)\n";

            Parser parser(tokens);
            auto statements = parser.parse();
            if (parser.hadError()) {
                std::cerr << "Error: Syntax errors found\n";
                return 1;
            }
            if (verbose) std::cout << "  [Parser]     OK (" << statements.size() << " statements)\n";

            SemanticAnalyzer analyzer;
            if (!analyzer.analyze(statements)) {
                std::cerr << "Error: Semantic analysis failed\n";
                return 1;
            }
            if (verbose) std::cout << "  [Semantics]  OK\n";

            Optimizer optimizer;
            optimizer.optimize(statements);

            // Generate WASM-targeted IR
            std::string wasmOutputDir = outputPath.empty() ? "dist" : outputPath;
            fs::create_directories(wasmOutputDir);
            std::string irPath = wasmOutputDir + "/app.ll";

            IRGenerator generator(irPath, wasmTarget);
            generator.generate(statements);
            if (verbose) std::cout << "  [IR Gen]     OK → " << irPath << "\n";

            // Run WASM compiler pipeline
            WasmCompiler wasmCompiler;
            std::string title = fs::path(resolvedPath).stem().string();
            auto result = wasmCompiler.compile(irPath, wasmOutputDir, title, useEmscripten);

            if (!result.success) {
                std::cerr << "Error: " << result.errorMessage << "\n";
                return 1;
            }

            std::cout << "\n[SUCCESS] WASM compilation complete!\n";
            std::cout << "  Output directory: " << wasmOutputDir << "/\n";
            if (!result.wasmPath.empty()) std::cout << "  WASM:    " << result.wasmPath << "\n";
            if (!result.jsPath.empty())   std::cout << "  Runtime: " << result.jsPath << "\n";
            if (!result.htmlPath.empty()) std::cout << "  HTML:    " << result.htmlPath << "\n";
            std::cout << "  Time:    " << result.compilationTime << "ms\n";
            std::cout << "\nTo run: serve the output directory and open index.html in a browser.\n";
            std::cout << "  e.g.: cd " << wasmOutputDir << " && python3 -m http.server 8080\n";

            return 0;

        } catch (const std::exception& e) {
            std::cerr << "Error: " << e.what() << "\n";
            return 1;
        }
    }

    // Handle web target (HTML transpilation from .stui files)
    if (targetStr == "web") {
        std::cout << "Compiling to HTML/CSS/JS (web)...\n";

        std::string resolvedPath;
        if (fs::is_directory(inputPath)) {
            auto resolved = resolveEntryPoint(inputPath);
            if (resolved) resolvedPath = *resolved;
            // Also check for .stui files
            if (resolvedPath.empty()) {
                fs::path srcDir = fs::path(inputPath) / "src";
                for (const auto& entry : fs::directory_iterator(fs::exists(srcDir) ? srcDir : fs::path(inputPath))) {
                    if (entry.path().extension() == ".stui") {
                        resolvedPath = entry.path().string();
                        break;
                    }
                }
            }
        } else {
            resolvedPath = inputPath;
        }

        if (resolvedPath.empty()) {
            std::cerr << "Error: Could not find source file in: " << inputPath << "\n";
            return 1;
        }

        // Must be a .stui file for HTML generation
        if (!resolvedPath.ends_with(".stui")) {
            std::cerr << "Error: --target web requires a .stui file (got: " << resolvedPath << ")\n";
            return 1;
        }

        try {
            std::ifstream file(resolvedPath);
            if (!file.is_open()) {
                std::cerr << "Error: Could not open file: " << resolvedPath << "\n";
                return 1;
            }
            std::stringstream buffer;
            buffer << file.rdbuf();
            std::string source = buffer.str();

            stui::STUILexer stuiLexer(source, resolvedPath);
            auto stuiTokens = stuiLexer.scanTokens();
            if (verbose) std::cout << "  [STUI Lexer]  OK (" << stuiTokens.size() << " tokens)\n";

            stui::STUIParser stuiParser(stuiTokens, resolvedPath);
            auto stuiFile = stuiParser.parse();
            if (verbose) std::cout << "  [STUI Parser] OK (" << stuiFile.components.size() << " components)\n";

            std::string webOutputDir = outputPath.empty() ? "dist" : outputPath;
            std::string title = fs::path(resolvedPath).stem().string();

            HTMLGenerator htmlGen;
            auto result = htmlGen.generate(stuiFile, webOutputDir, title);

            if (!result.success) {
                std::cerr << "Error: " << result.errorMessage << "\n";
                return 1;
            }

            std::cout << "\n[SUCCESS] Web compilation complete!\n";
            std::cout << "  Output: " << webOutputDir << "/\n";
            std::cout << "  HTML:   " << result.htmlPath << "\n";
            std::cout << "  CSS:    " << result.cssPath << "\n";
            std::cout << "  JS:     " << result.jsPath << "\n";
            std::cout << "\nTo run: cd " << webOutputDir << " && python3 -m http.server 8080\n";
            return 0;

        } catch (const stui::STUIParseError& e) {
            std::cerr << "Error: " << e.what() << "\n";
            return 1;
        } catch (const std::exception& e) {
            std::cerr << "Error: " << e.what() << "\n";
            return 1;
        }
    }

    // Native target: an executable that carries the program and the interpreter
    // (see BUNDLES above; optimisation flags have nothing to act on and are accepted
    // for compatibility)
    (void)optLevel;
    std::string builtPath;
    int status = writeBundle(inputPath, outputPath, verbose, &builtPath);
    if (status != 0) return status;
    if (runBinary) {
        if (verbose) std::cout << "Executing: " << builtPath << std::endl;
        std::cout.flush();
        std::string runCmd = "\"" + builtPath + "\"";
        return std::system(runCmd.c_str()) == 0 ? 0 : 1;
    }
    return 0;
}

// ============================================================================
// RUN (INTERPRETER)
// ============================================================================

// Helper function to find stratos.conf in current or parent directories
std::optional<std::string> findProjectConfig(const std::string& startDir = ".") {
    // An empty start directory (the parent of a bare file name such as `main.st`) means the cwd
    fs::path currentPath = fs::absolute(startDir.empty() ? std::string(".") : startDir);

    // Search up to 5 levels up
    for (int i = 0; i < 5; i++) {
        fs::path configPath = currentPath / "stratos.conf";
        if (fs::exists(configPath)) {
            return configPath.string();
        }

        // Move to parent directory
        fs::path parent = currentPath.parent_path();
        if (parent == currentPath) {
            break; // Reached root
        }
        currentPath = parent;
    }

    return std::nullopt;
}

// Helper function to resolve entry point file
std::optional<std::string> resolveEntryPoint(const std::string& inputPath) {
    // If the input path exists as-is and is a file, use it
    if (fs::is_regular_file(inputPath)) {
        return inputPath;
    }

    // If the input path is a directory, look inside it
    if (fs::is_directory(inputPath)) {
        fs::path dirPath = inputPath;

        // Look for stratos.conf in the directory
        fs::path configPath = dirPath / "stratos.conf";
        if (fs::exists(configPath)) {
            auto configOpt = ProjectConfigParser::parse(configPath.string());
            if (configOpt && !configOpt->entry.empty()) {
                fs::path entryPath = dirPath / configOpt->entry;
                if (fs::is_regular_file(entryPath)) {
                    return entryPath.string();
                }
            }
        }

        // Try main.st in the directory
        fs::path mainPath = dirPath / "main.st";
        if (fs::is_regular_file(mainPath)) {
            return mainPath.string();
        }

        // Try src/main.st in the directory
        fs::path srcMainPath = dirPath / "src" / "main.st";
        if (fs::is_regular_file(srcMainPath)) {
            return srcMainPath.string();
        }

        // Try main.stui in the directory
        fs::path mainStuiPath = dirPath / "main.stui";
        if (fs::is_regular_file(mainStuiPath)) {
            return mainStuiPath.string();
        }

        // Try src/main.stui in the directory
        fs::path srcMainStuiPath = dirPath / "src" / "main.stui";
        if (fs::is_regular_file(srcMainStuiPath)) {
            return srcMainStuiPath.string();
        }
    }

    // Try adding .st extension
    std::string withExtension = inputPath + ".st";
    if (fs::is_regular_file(withExtension)) {
        return withExtension;
    }

    // Look for stratos.conf in current directory
    auto configPathOpt = findProjectConfig();
    if (configPathOpt) {
        auto configOpt = ProjectConfigParser::parse(*configPathOpt);
        if (configOpt) {
            // Check if entry is set
            if (!configOpt->entry.empty()) {
                fs::path entryPath = fs::path(*configPathOpt).parent_path() / configOpt->entry;
                if (fs::is_regular_file(entryPath)) {
                    return entryPath.string();
                }
            }
        }
    }

    // Try main.st in current directory
    if (fs::is_regular_file("main.st")) {
        return "main.st";
    }

    // Try main.st in src/ directory
    if (fs::is_regular_file("src/main.st")) {
        return "src/main.st";
    }

    return std::nullopt;
}

int handleRun(int argc, char* argv[]) {
    // Parse arguments
    std::string inputPath;
    bool verbose = false;
    bool devtools = false;

    // Parse arguments - allow running without specifying file (will use stratos.conf)
    int argIdx = 2;
    if (argc > 2) {
        // Check if first argument is an option or a file path
        std::string firstArg = argv[2];
        if (firstArg == "-v" || firstArg == "--verbose") {
            verbose = true;
            argIdx = 3;
        } else if (firstArg == "--devtools") {
            devtools = true;
            argIdx = 3;
        } else {
            inputPath = argv[2];
            argIdx = 3;
        }
    }

    // Parse remaining options; everything after `--` belongs to the program (os.args())
    for (int i = argIdx; i < argc; i++) {
        std::string arg = argv[i];
        if (arg == "--") {
            std::vector<std::string> programArgs;
            for (int k = i + 1; k < argc; k++) programArgs.push_back(argv[k]);
            NativeRegistry::setProgramArgs(programArgs);
            break;
        }
        if (arg == "-v" || arg == "--verbose") {
            verbose = true;
        } else if (arg == "--devtools") {
            devtools = true;
        } else if (inputPath.empty()) {
            inputPath = arg;
        }
    }

    // If no input path specified, use empty string to trigger stratos.conf lookup
    if (inputPath.empty()) {
        // Check if stratos.conf exists in current directory
        if (!fs::exists("stratos.conf")) {
            std::cerr << "Error: No input file specified and no stratos.conf found in current directory\n\n";
            std::cerr << "Usage: stratos run [file.st] [options]\n";
            std::cerr << "   or: stratos run (in directory with stratos.conf)\n";
            return 1;
        }
        // Set inputPath to current directory to trigger config lookup
        inputPath = ".";
    }

    // Resolve the entry point file
    auto resolvedPathOpt = resolveEntryPoint(inputPath);
    if (!resolvedPathOpt) {
        std::cerr << "Error: Could not find entry point file.\n";
        std::cerr << "Searched for:\n";
        std::cerr << "  - " << inputPath << "\n";
        if (fs::is_directory(inputPath)) {
            std::cerr << "  - " << inputPath << "/stratos.conf entry\n";
            std::cerr << "  - " << inputPath << "/main.st\n";
            std::cerr << "  - " << inputPath << "/src/main.st\n";
            std::cerr << "  - " << inputPath << "/main.stui\n";
            std::cerr << "  - " << inputPath << "/src/main.stui\n";
        } else {
            std::cerr << "  - " << inputPath << ".st\n";
        }
        std::cerr << "  - Entry point from stratos.conf (current dir)\n";
        std::cerr << "  - main.st (current dir)\n";
        std::cerr << "  - src/main.st (current dir)\n";
        return 1;
    }

    std::string resolvedPath = *resolvedPathOpt;

    // If the resolved entry point is a .stui file, delegate to STUI handler
    if (resolvedPath.ends_with(".stui")) {
        // Build synthetic argv for handleSTUI: stratos run <resolved.stui> [options]
        std::vector<std::string> stuiArgs = {"stratos", "run", resolvedPath};
        if (verbose) stuiArgs.push_back("-v");
        std::vector<char*> stuiArgv;
        for (auto& s : stuiArgs) stuiArgv.push_back(s.data());
        return handleSTUI(static_cast<int>(stuiArgv.size()), stuiArgv.data());
    }

    fs::path projectRoot;
    fs::path resolvedPathFs = resolvedPath;

    // Determine project root. If resolvedPath is in src/, project root is its grandparent.
    // Otherwise, it's the parent.
    if (resolvedPathFs.parent_path().filename() == "src") {
        projectRoot = resolvedPathFs.parent_path().parent_path();
    } else {
        projectRoot = resolvedPathFs.parent_path();
    }

    if (verbose) {
        std::cout << "Resolved entry point: " << resolvedPath << std::endl;
        std::cout << "Inferred project root: " << projectRoot << std::endl;
    }

    // Collect source files to compile
    std::vector<std::string> sourceFiles;

    // If the input was a single file (not a directory or project), only compile that file
    bool isSingleFileMode = !fs::is_directory(inputPath) && inputPath != ".";

    if (isSingleFileMode) {
        // Single file mode: only compile the specified file
        sourceFiles.push_back(resolvedPath);
    } else {
        // Project mode: collect all .st files in the project's src directory
        fs::path srcDir = projectRoot / "src";
        if (fs::exists(srcDir) && fs::is_directory(srcDir)) {
            for (const auto& entry : fs::recursive_directory_iterator(srcDir)) {
                if (entry.path().extension() == ".st") {
                    sourceFiles.push_back(entry.path().string());
                }
            }
            // The order a directory is listed in differs between file systems. Files are
            // loaded in name order, the entry point last: when two files define the same
            // function (several have a `main`), the entry point's is the one that counts.
            std::error_code samePath;
            fs::path entryFile = fs::weakly_canonical(resolvedPath, samePath);
            std::sort(sourceFiles.begin(), sourceFiles.end());
            std::stable_partition(sourceFiles.begin(), sourceFiles.end(), [&](const std::string& file) {
                std::error_code ec;
                return fs::weakly_canonical(file, ec) != entryFile;
            });
        } else {
            // If no src/ directory, just use the resolved entry point
            sourceFiles.push_back(resolvedPath);
        }
    }

    if (sourceFiles.empty()) {
        std::cerr << "Error: No Stratos source files found\n";
        return 1;
    }

    // Start DevTools server if requested
    std::unique_ptr<DevToolsServer> devtoolsServer;
    std::shared_ptr<DevToolsSink> devtoolsSink;

    if (devtools) {
        devtoolsServer = std::make_unique<DevToolsServer>(9222);
        devtoolsServer->start();

        // Add DevToolsSink to logger
        devtoolsSink = std::make_shared<DevToolsSink>(devtoolsServer.get());
        Logger::instance().addSink(devtoolsSink);

        // Connect MemoryProfiler to DevTools
        MemoryProfiler::instance().setDevToolsServer(devtoolsServer.get());

        // Connect DebugEngine to DevTools
        DebugEngine::instance().setDevToolsServer(devtoolsServer.get());

        // Connect NetworkMonitor to DevTools
        NetworkMonitor::instance().setDevToolsServer(devtoolsServer.get());

        // Connect Profiler to DevTools
        Profiler::instance().setDevToolsServer(devtoolsServer.get());

        std::cout << "\n";
        std::cout << "═══════════════════════════════════════════════════════\n";
        std::cout << "  Stratos DevTools Server\n";
        std::cout << "═══════════════════════════════════════════════════════\n";
        std::cout << "  Server:  http://localhost:9222\n";
        std::cout << "  UI:      http://localhost:9222 (built-in)\n";
        std::cout << "═══════════════════════════════════════════════════════\n";
        std::cout << "\n";
    }

    // --- Compile all files ---
    std::vector<std::unique_ptr<Stmt>> allStatements;
    bool compilationSuccess = true;
    std::string compilationErrorMessage;
    auto startCompile = std::chrono::high_resolution_clock::now();

    for (const auto& file : sourceFiles) {
        if (verbose) std::cout << "  Processing: " << file << std::endl;

        std::ifstream inFile(file);
        if (!inFile.is_open()) {
            compilationSuccess = false;
            compilationErrorMessage = "Could not open file: " + file;
            break;
        }

        std::stringstream buffer;
        buffer << inFile.rdbuf();
        std::string source = buffer.str();

        try {
            Lexer lexer(source, file);
            std::vector<Token> tokens = lexer.scanTokens();

            Parser parser(tokens);
            std::vector<std::unique_ptr<Stmt>> statements = parser.parse();
            if (parser.hadError()) {
                throw std::runtime_error("Syntax errors found");
            }

            // Move statements to combined list
            for (auto& stmt : statements) {
                // Enforce "package main" for files at project root
                if (auto* pkgDecl = dynamic_cast<PackageDecl*>(stmt.get())) {
                    fs::path filePath = fs::absolute(file);
                    fs::path rootPath = fs::absolute(projectRoot.empty() ? fs::path(".") : fs::path(projectRoot));
                    
                    // Check if file is directly in project root
                    // We compare parent path. Note: projectRoot might not have trailing slash, so parent_path comparison is safe.
                    if (filePath.parent_path() == rootPath) {
                        if (pkgDecl->name.lexeme != "main") {
                             compilationSuccess = false;
                             compilationErrorMessage = "Error in " + file + ": Files at the project root must be in 'package main', found 'package " + pkgDecl->name.lexeme + "'. (See https://stratos-lang.org/docs/packages)";
                             break;
                        }
                    } else {
                         // Non-root file: if package is not "main", it must match the directory name
                         if (pkgDecl->name.lexeme != "main") {
                             std::string dirName = filePath.parent_path().filename().string();
                             if (pkgDecl->name.lexeme != dirName) {
                                  compilationSuccess = false;
                                  compilationErrorMessage = "Error in " + file + ": Package name '" + pkgDecl->name.lexeme + "' does not match directory name '" + dirName + "'.";
                                  break;
                             }
                         }
                    }
                }
                
                allStatements.push_back(std::move(stmt));
            }
            if (!compilationSuccess) break;
        } catch (const std::exception& e) {
            compilationSuccess = false;
            compilationErrorMessage = "Error in " + file + ": " + e.what();
            break;
        }
    }

    if (compilationSuccess) {
        try {
            // Load memory configuration from stratos.conf if available
            MemoryModeConfig memConfig;
            fs::path configPath = projectRoot / "stratos.conf";
            if (fs::exists(configPath)) {
                auto configOpt = ProjectConfigParser::parse(configPath.string());
                if (configOpt) {
                    memConfig.gcEnabled = configOpt->memory.gc;
                    memConfig.allowManualMemory = configOpt->memory.allowManual;
                    if (verbose && !memConfig.gcEnabled) {
                        std::cout << "  [Memory]    GC disabled (manual memory management mode)" << std::endl;
                    }
                }
            }

            // Semantic Analysis on all statements
            SemanticAnalyzer analyzer(projectRoot.string(), memConfig);
            if (!analyzer.analyze(allStatements)) {
                compilationSuccess = false;
                compilationErrorMessage = "Semantic analysis failed";
            }
        } catch (const std::exception& e) {
            compilationSuccess = false;
            compilationErrorMessage = std::string(e.what());
        }
    }

    auto endCompile = std::chrono::high_resolution_clock::now();
    auto durationCompile = std::chrono::duration_cast<std::chrono::milliseconds>(endCompile - startCompile);

    if (!compilationSuccess) {
        std::cerr << "Compilation failed: " << compilationErrorMessage << std::endl;
        if (devtoolsServer) devtoolsServer->stop();
        return 1;
    }
    if (verbose) {
        std::cout << "Compilation successful in " << durationCompile.count() << "ms\n";
        std::cout << "  [Executing...]" << std::endl;
    }

    // --- Execute ---
    try {
        Interpreter interpreter(projectRoot.string());

        // Connect debug engine and profiler if DevTools is enabled
        if (devtools) {
            interpreter.setDebugEngine(&DebugEngine::instance());

            // Load source files into DebugEngine for source viewing
            for (const auto& file : sourceFiles) {
                std::ifstream srcFile(file);
                if (srcFile.is_open()) {
                    std::stringstream buf;
                    buf << srcFile.rdbuf();
                    DebugEngine::instance().addSourceFile(file, buf.str());
                }
            }
        }

        interpreter.execute(std::move(allStatements)); // Interprets all declarations

        // Call main function
        std::vector<RuntimeValue> emptyArgs;
        interpreter.callFunction("main", emptyArgs);
        if (verbose) std::cout << "  [Execution] Complete" << std::endl;
    } catch (const ReturnException& e) {
        if (verbose) std::cout << "  [Execution] Complete" << std::endl;
    } catch (const std::runtime_error& e) {
        std::string err = e.what();
        if (err.find("Undefined function: main") == std::string::npos) {
            std::cerr << "Runtime error: " << err << std::endl;
            std::cerr << Interpreter::errorTraceFor(err); // Where it was raised, when known
            if (devtoolsServer) devtoolsServer->stop();
            return 1;
        }
        if (verbose) std::cout << "  [Execution] Complete (no main function)" << std::endl;
    }

    // Stop DevTools server
    if (devtoolsServer) {
        devtoolsServer->stop();
    }

    return 0;
}

// ============================================================================
// TEST RUNNER
// ============================================================================

struct TestResult {
    std::string testName;
    bool passed;
    std::string errorMessage;
    double executionTime;
};

// `stratos test [path] [-v]`: runs every *_test.st file under the path (the current
// directory by default), each as its own program. A file passes when it exits with 0 and
// prints no "[FAIL]" line (what the assertions of std/testing print).
static std::string shellQuoted(const std::string& text) {
#ifdef _WIN32
    return "\"" + text + "\"";
#else
    std::string quoted = "'";
    for (char c : text) {
        if (c == '\'') quoted += "'\\''";
        else quoted += c;
    }
    return quoted + "'";
#endif
}

int handleTest(int argc, char* argv[]) {
    bool verbose = false;
    std::string root = ".";

    for (int i = 2; i < argc; i++) {
        std::string arg = argv[i];
        if (arg == "-v" || arg == "--verbose") {
            verbose = true;
        } else if (!arg.empty() && arg[0] != '-') {
            root = arg;
        } else {
            std::cerr << "Error: unknown option for 'stratos test': " << arg << std::endl;
            return 1;
        }
    }
    if (!fs::exists(root)) {
        std::cerr << "Error: no such file or directory: " << root << std::endl;
        return 1;
    }

    const std::string suffix = "_test.st";
    auto isTestFile = [&](const fs::path& path) {
        std::string name = path.filename().string();
        return name.size() > suffix.size() && name.compare(name.size() - suffix.size(), suffix.size(), suffix) == 0;
    };
    std::vector<std::string> files;
    if (fs::is_regular_file(root)) {
        files.push_back(root);
    } else {
        std::error_code ec;
        for (auto it = fs::recursive_directory_iterator(root, fs::directory_options::skip_permission_denied, ec);
             !ec && it != fs::recursive_directory_iterator(); it.increment(ec)) {
            std::string name = it->path().filename().string();
            if (it->is_directory(ec)) {
                // Build output, fetched dependencies and hidden directories hold no tests of this project
                if (name == "build" || name == "deps" || name == "node_modules" || (name.size() > 1 && name[0] == '.')) {
                    it.disable_recursion_pending();
                }
                continue;
            }
            if (isTestFile(it->path())) files.push_back(it->path().string());
        }
        std::sort(files.begin(), files.end());
    }
    if (files.empty()) {
        std::cout << "No test files (*_test.st) found under " << root << std::endl;
        return 0;
    }

    std::string self = ownExecutablePath();
    if (self.empty()) self = argv[0];

    std::vector<TestResult> results;
    int passed = 0;
    int failed = 0;
    for (const auto& file : files) {
        TestResult result;
        result.testName = file;
        auto start = std::chrono::steady_clock::now();
        std::string output;
        int status = -1;
        std::string command = shellQuoted(self) + " run " + shellQuoted(file) + " 2>&1";
#ifdef _WIN32
        FILE* pipe = _popen(("\"" + command + "\"").c_str(), "r");
#else
        FILE* pipe = popen(command.c_str(), "r");
#endif
        if (pipe) {
            char buffer[4096];
            size_t count = 0;
            while ((count = fread(buffer, 1, sizeof(buffer), pipe)) > 0) output.append(buffer, count);
#ifdef _WIN32
            status = _pclose(pipe);
#else
            status = pclose(pipe);
            if (status != -1 && WIFEXITED(status)) status = WEXITSTATUS(status);
            else if (status != -1) status = 1; // Ended by a signal
#endif
        }
        result.executionTime = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
        bool reportedFailure = output.rfind("[FAIL]", 0) == 0 || output.find("\n[FAIL]") != std::string::npos;
        result.passed = status == 0 && !reportedFailure;
        if (!result.passed) {
            result.errorMessage = status != 0 ? "exit code " + std::to_string(status) : "an assertion failed";
        }
        (result.passed ? passed : failed)++;
        std::cout << (result.passed ? "PASS  " : "FAIL  ") << file;
        if (!result.passed) std::cout << "  (" << result.errorMessage << ")";
        std::cout << "\n";
        if ((verbose || !result.passed) && !output.empty()) {
            std::istringstream lines(output);
            std::string line;
            while (std::getline(lines, line)) std::cout << "      " << line << "\n";
        }
        results.push_back(result);
    }

    std::cout << "\nTest files: " << (passed + failed) << "   passed: " << passed << "   failed: " << failed << "\n";
    return (failed > 0) ? 1 : 0;
}

// ============================================================================
// PROJECT BUILD
// ============================================================================

CompileResult compileMultipleFiles(const std::vector<std::string>& files, const std::string& outputPath, bool verbose, const std::string& projectRoot, MemoryModeConfig memConfig) {
    CompileResult result;
    auto start = std::chrono::high_resolution_clock::now();

    // Collect all statements from all files
    std::vector<std::unique_ptr<Stmt>> allStatements;

    for (const auto& file : files) {
        if (verbose) std::cout << "  Processing: " << file << std::endl;

        std::ifstream inFile(file);
        if (!inFile.is_open()) {
            result.success = false;
            result.errorMessage = "Could not open file: " + file;
            return result;
        }

        std::stringstream buffer;
        buffer << inFile.rdbuf();
        std::string source = buffer.str();

        try {
            Lexer lexer(source, file);
            std::vector<Token> tokens = lexer.scanTokens();

            Parser parser(tokens);
            std::vector<std::unique_ptr<Stmt>> statements = parser.parse();
            if (parser.hadError()) {
                throw std::runtime_error("Syntax errors found");
            }

            // Move statements to combined list
            for (auto& stmt : statements) {
                allStatements.push_back(std::move(stmt));
            }
        } catch (const std::exception& e) {
            result.success = false;
            result.errorMessage = "Error in " + file + ": " + e.what();
            return result;
        }
    }

    try {
        // Semantic Analysis on all statements
        SemanticAnalyzer analyzer(projectRoot, memConfig);
        if (!analyzer.analyze(allStatements)) {
            result.success = false;
            result.errorMessage = "Semantic analysis failed";
            return result;
        }

        // Optimization
        Optimizer optimizer;
        optimizer.optimize(allStatements);

        // Code Generation
        IRGenerator generator(outputPath);
        generator.generate(allStatements);

        result.success = true;
    } catch (const std::exception& e) {
        result.success = false;
        result.errorMessage = std::string(e.what());
    }

    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    result.compilationTime = duration.count();

    return result;
}

// ============================================================================
// DEPENDENCY MANAGEMENT
// ============================================================================

int handleGet(int argc, char* argv[]) {
    bool verbose = false;
    bool update = false;
    bool verify = false;
    std::string url;

    // Parse options
    for (int i = 2; i < argc; i++) {
        std::string arg = argv[i];
        if (arg == "-v" || arg == "--verbose") {
            verbose = true;
        } else if (arg == "--update") {
            update = true;
        } else if (arg == "--verify") {
            verify = true;
        } else if (!arg.starts_with("-")) {
            url = arg;
        }
    }

    // Get current directory as project root
    std::string projectRoot = fs::current_path().string();

    // Handle --verify flag
    if (verify) {
        bool success = LockFileManager::verify(projectRoot);
        return success ? 0 : 1;
    }

    DependencyManager depMgr(projectRoot);

    // Handle --update flag
    if (update) {
        std::cout << "Updating all dependencies...\n" << std::endl;
        bool success = depMgr.updateAllDependencies(verbose);

        if (success) {
            // Generate lock file after successful update
            std::cout << "\nGenerating lock file...\n";
            LockFileManager::generate(projectRoot);
        }

        return success ? 0 : 1;
    }

    // Handle normal get operations
    if (url.empty()) {
        // No URL provided - fetch all dependencies from stratos.conf
        std::cout << "Fetching all dependencies from stratos.conf...\n" << std::endl;
        bool success = depMgr.fetchAllDependencies(verbose);

        if (success) {
            // Generate lock file after successful fetch
            std::cout << "\nGenerating lock file...\n";
            LockFileManager::generate(projectRoot);
        }

        return success ? 0 : 1;
    } else {
        // Fetch specific dependency
        bool success = depMgr.fetchDependency(url, verbose);
        return success ? 0 : 1;
    }
}

int handleBuild(int argc, char* argv[]) {
    std::string projectDir = ".";
    bool verbose = false;

    // Parse options
    for (int i = 2; i < argc; i++) {
        std::string arg = argv[i];
        if (arg == "-v" || arg == "--verbose") {
            verbose = true;
        } else if (!arg.starts_with("-")) {
            projectDir = arg;
        }
    }

    // Look for stratos.conf
    std::string configPath = projectDir + "/stratos.conf";
    if (!fs::exists(configPath)) {
        std::cerr << "Error: No stratos.conf found in " << projectDir << std::endl;
        return 1;
    }

    // Parse config
    auto configOpt = ProjectConfigParser::parse(configPath);
    if (!configOpt) {
        std::cerr << "Error: Failed to parse stratos.conf" << std::endl;
        return 1;
    }

    ProjectConfig config = *configOpt;
    std::string projectRoot = ProjectConfigParser::getProjectRoot(configPath);

    std::cout << "Building project: " << config.name << " v" << config.version << "\n";
    if (verbose) {
        std::cout << "Project root: " << projectRoot << "\n";
        std::cout << "Project type: " << config.type << "\n";
    }

    // Determine source files
    std::vector<std::string> sourceFiles;

    if (!config.sources.empty()) {
        // Use explicit source list from config
        for (const auto& src : config.sources) {
            std::string fullPath = projectRoot + "/" + src;
            if (fs::exists(fullPath)) {
                sourceFiles.push_back(fullPath);
            } else {
                std::cerr << "Warning: Source file not found: " << fullPath << std::endl;
            }
        }
    } else if (!config.entry.empty()) {
        // Use entry point
        sourceFiles.push_back(projectRoot + "/" + config.entry);
    } else if (!config.stuiEntry.empty()) {
        // STUI entry point — delegate to web/stui compilation
        std::string stuiPath = projectRoot + "/" + config.stuiEntry;
        if (fs::exists(stuiPath)) {
            std::cout << "Detected .stui entry point, compiling to web...\n";
            // Build argv for handleCompile with --target web
            std::vector<std::string> fakeArgs = {"stratos", "compile", projectDir, "--target", "web"};
            std::vector<char*> fakeArgv;
            for (auto& s : fakeArgs) fakeArgv.push_back(s.data());
            return handleCompile(fakeArgv.size(), fakeArgv.data());
        }
    } else {
        // Scan for .stui files in src/
        fs::path srcDir = fs::path(projectDir) / "src";
        if (fs::exists(srcDir)) {
            for (const auto& entry : fs::directory_iterator(srcDir)) {
                if (entry.path().extension() == ".stui") {
                    std::cout << "Found .stui file: " << entry.path() << ", compiling to web...\n";
                    std::vector<std::string> fakeArgs = {"stratos", "compile", projectDir, "--target", "web"};
                    std::vector<char*> fakeArgv;
                    for (auto& s : fakeArgs) fakeArgv.push_back(s.data());
                    return handleCompile(fakeArgv.size(), fakeArgv.data());
                }
            }
        }
        std::cerr << "Error: No entry point or source files specified in config" << std::endl;
        return 1;
    }

    if (sourceFiles.empty()) {
        std::cerr << "Error: No source files to compile" << std::endl;
        return 1;
    }

    // An executable that carries the program and the interpreter (see BUNDLES above).
    // The output path is build.output from stratos.conf, or build/<name>.
    return writeBundle(projectDir, "", verbose, nullptr);
}

// ============================================================================
// PROJECT CREATION - stratos new
// ============================================================================

int handleNew(int argc, char* argv[]) {
    if (argc < 3) {
        std::cerr << "Error: No project name specified.\n";
        std::cerr << "Usage: stratos new <project-name>\n";
        std::cerr << "Example: stratos new my-app\n";
        return 1;
    }

    std::string projectName = argv[2];
    std::cout << "Creating new Stratos project: " << projectName << "\n";

    // Validate project name
    if (projectName.empty() || projectName[0] == '-') {
        std::cerr << "Error: Invalid project name\n";
        return 1;
    }

    // Check if directory already exists
    if (fs::exists(projectName)) {
        std::cerr << "Error: Directory '" << projectName << "' already exists\n";
        return 1;
    }

    // Create project structure
    try {
        fs::create_directory(projectName);
        fs::create_directory(projectName + "/src");
        fs::create_directory(projectName + "/build");
        fs::create_directory(projectName + "/libs");
        fs::create_directory(projectName + "/tests");

        std::cout << "Created directory structure:\n";
        std::cout << "  " << projectName << "/\n";
        std::cout << "  ├── src/\n";
        std::cout << "  ├── build/\n";
        std::cout << "  ├── libs/\n";
        std::cout << "  ├── tests/\n";
        std::cout << "  ├── stratos.conf\n";
        std::cout << "  ├── README.md\n";
        std::cout << "  └── .gitignore\n\n";

        // Create stratos.conf
        std::ofstream confFile(projectName + "/stratos.conf");
        confFile << "project {\n";
        confFile << "  name = " << projectName << "\n";
        confFile << "  version = \"1.0.0\"\n";
        confFile << "  description = \"A new Stratos project\"\n";
        confFile << "  authors = [\"Your Name\"]\n";
        confFile << "  keywords = ["<< projectName <<"]\n # Keywords for dependancies search ";
        confFile << "  categories = [""]\n # similar to crates.io  Categories";
        confFile << "  license = \"MIT\"\n";
        confFile << "  repository = \"https://github.com/yourname/" << projectName << "\"\n";
        confFile << "  documentation = \"https://github.com/yourname/" << projectName << "\"\n";
        confFile << "}\n\n";
        confFile << "build {\n";
        confFile << "  entry = src/main.st\n";
        confFile << "  output = build/" << projectName << "\n";
        confFile << "}\n\n";
        confFile << "memory {\n";
        confFile << "  # gc = true           # Enable garbage collection (default: true)\n";
        confFile << "  # allow_manual = false # Allow manual memory management alongside GC\n";
        confFile << "}\n\n";
        confFile << "dependencies = [\n";
        confFile << "  # {\n";
        confFile << "  #   name = \"example\"\n";
        confFile << "  #   url = \"https://github.com/example/lib\"\n";
        confFile << "  #   tag = \"v1.0.0\"\n";
        confFile << "  # }\n";
        confFile << "]\n";
        confFile.close();

        // Create main.st
        std::ofstream mainFile(projectName + "/src/main.st");
        mainFile << "package main;\n\n";
        mainFile << "use log;\n";
        mainFile << "use math;\n\n";
        mainFile << "fn main() {\n";
        mainFile << "    log.info(\"Hello from " << projectName << "!\");\n";
        mainFile << "    \n";
        mainFile << "    val result = math.sqrt(16.0);\n";
        mainFile << "    log.info(\"Square root of 16 is: \" + result);\n";
        mainFile << "}\n";
        mainFile.close();

        // Create README.md
        std::ofstream readmeFile(projectName + "/README.md");
        readmeFile << "# " << projectName << "\n\n";
        readmeFile << "A Stratos project.\n\n";
        readmeFile << "## Building\n\n";
        readmeFile << "```bash\n";
        readmeFile << "cd " << projectName << "\n";
        readmeFile << "stratos build\n";
        readmeFile << "```\n\n";
        readmeFile << "## Running\n\n";
        readmeFile << "```bash\n";
        readmeFile << "./build/" << projectName << "\n";
        readmeFile << "```\n\n";
        readmeFile << "## Testing\n\n";
        readmeFile << "```bash\n";
        readmeFile << "stratos test\n";
        readmeFile << "```\n";
        readmeFile.close();

        // Create .gitignore
        std::ofstream gitignoreFile(projectName + "/.gitignore");
        gitignoreFile << "build/\n";
        gitignoreFile << "*.ll\n";
        gitignoreFile << "*.o\n";
        gitignoreFile << "*.exe\n";
        gitignoreFile << ".vscode/\n";
        gitignoreFile << ".idea/\n";
        gitignoreFile.close();

        std::cout << "✓ Project created successfully!\n\n";
        std::cout << "Next steps:\n";
        std::cout << "  cd " << projectName << "\n";
        std::cout << "  stratos build\n";
        std::cout << "  ./build/" << projectName << "\n\n";

        return 0;

    } catch (const std::exception& e) {
        std::cerr << "Error creating project: " << e.what() << std::endl;
        return 1;
    }
}

// ============================================================================
// DOCUMENTATION GENERATION
// ============================================================================

int handleDocGenerate(int argc, char* argv[]) {
    // Parse arguments
    std::string sourceDir = "src";
    std::string outputDir = "docs";
    std::string format = "html";
    std::string projectTitle = "Stratos Documentation";
    bool verbose = false;

    for (int i = 3; i < argc; i++) {
        std::string arg = argv[i];

        if ((arg == "-s" || arg == "--source") && i + 1 < argc) {
            sourceDir = argv[++i];
        } else if ((arg == "-o" || arg == "--output") && i + 1 < argc) {
            outputDir = argv[++i];
        } else if ((arg == "-f" || arg == "--format") && i + 1 < argc) {
            format = argv[++i];
        } else if ((arg == "-t" || arg == "--title") && i + 1 < argc) {
            projectTitle = argv[++i];
        } else if (arg == "-v" || arg == "--verbose") {
            verbose = true;
        }
    }

    // Validate format
    if (format != "html" && format != "markdown" && format != "md" && format != "json") {
        std::cerr << "Error: Invalid format '" << format << "'\n";
        std::cerr << "Supported formats: html, markdown (or md), json\n";
        return 1;
    }

    // Normalize format
    if (format == "md") format = "markdown";

    // Check source directory
    if (!fs::exists(sourceDir) || !fs::is_directory(sourceDir)) {
        std::cerr << "Error: Source directory not found: " << sourceDir << "\n";
        return 1;
    }

    std::cout << "Generating " << format << " documentation...\n";
    std::cout << "Source: " << sourceDir << "\n";
    std::cout << "Output: " << outputDir << "\n\n";

    // Create complete documentation
    auto completeDoc = std::make_unique<Documentation>();
    completeDoc->projectName = projectTitle;

    int filesProcessed = 0;
    int filesWithDocs = 0;

    // Process all .st files in source directory
    for (const auto& entry : fs::recursive_directory_iterator(sourceDir)) {
        if (entry.path().extension() != ".st") continue;

        filesProcessed++;
        std::string filePath = entry.path().string();

        if (verbose) {
            std::cout << "Processing: " << filePath << "\n";
        }

        // Read source file
        std::ifstream file(filePath);
        if (!file.is_open()) {
            std::cerr << "Warning: Could not open " << filePath << "\n";
            continue;
        }

        std::stringstream buffer;
        buffer << file.rdbuf();
        std::string source = buffer.str();

        try {
            // Lex
            Lexer lexer(source, filePath);
            std::vector<Token> tokens = lexer.scanTokens();

            // Parse
            Parser parser(tokens);
            std::vector<std::unique_ptr<Stmt>> statements = parser.parse();

            // Extract documentation
            DocExtractor extractor(filePath);
            auto fileDoc = extractor.extract(statements);

            // Merge into complete documentation
            for (auto& pkg : fileDoc->packages) {
                if (!pkg->functions.empty() || !pkg->classes.empty() ||
                    !pkg->variables.empty() || !pkg->doc.isEmpty()) {
                    filesWithDocs++;
                }
                completeDoc->packages.push_back(std::move(pkg));
            }

        } catch (const std::exception& e) {
            std::cerr << "Warning: Error processing " << filePath << ": "
                      << e.what() << "\n";
        }
    }

    std::cout << "\nProcessed " << filesProcessed << " file(s)\n";
    std::cout << "Found documentation in " << filesWithDocs << " file(s)\n";
    std::cout << "Total packages: " << completeDoc->packages.size() << "\n\n";

    // Generate output
    try {
        // Create output directory
        fs::create_directories(outputDir);

        if (format == "html") {
            std::cout << "Generating HTML documentation...\n";
            HTMLDocGenerator generator;
            generator.generate(*completeDoc, outputDir);
            std::cout << "HTML documentation generated in: " << outputDir << "\n";
            std::cout << "Open " << outputDir << "/index.html in your browser\n";
        } else if (format == "markdown") {
            std::cout << "Generating Markdown documentation...\n";
            MarkdownDocGenerator generator;
            generator.generate(*completeDoc, outputDir);
            std::cout << "Markdown documentation generated in: " << outputDir << "\n";
        } else if (format == "json") {
            std::cout << "Generating JSON documentation...\n";
            JSONDocGenerator generator;
            std::string jsonPath = outputDir + "/documentation.json";
            generator.generate(*completeDoc, jsonPath);
            std::cout << "JSON documentation generated: " << jsonPath << "\n";
        }

        std::cout << "\n✓ Documentation generation complete!\n";
        return 0;

    } catch (const std::exception& e) {
        std::cerr << "Error generating documentation: " << e.what() << "\n";
        return 1;
    }
}

int handleDoc(int argc, char* argv[]) {
    if (argc < 3) {
        std::cerr << "Error: doc command requires subcommand\n";
        std::cerr << "Usage: stratos doc generate [options]\n";
        std::cerr << "\nOptions:\n";
        std::cerr << "  -s, --source <dir>       Source directory (default: src/)\n";
        std::cerr << "  -o, --output <dir>       Output directory (default: docs/)\n";
        std::cerr << "  -f, --format <fmt>       Output format: html, markdown, json (default: html)\n";
        std::cerr << "  -t, --title <name>       Project title\n";
        std::cerr << "  -v, --verbose            Verbose output\n";
        return 1;
    }

    std::string subcommand = argv[2];

    if (subcommand == "generate") {
        return handleDocGenerate(argc, argv);
    }

    std::cerr << "Unknown doc subcommand: " << subcommand << "\n";
    std::cerr << "Available subcommands: generate\n";
    return 1;
}

int handleFmt(int argc, char* argv[]) {
    // Parse arguments
    std::vector<std::string> inputPaths;
    bool writeToFile = false;
    bool checkOnly = false;
    bool verbose = false;

    if (argc < 3) {
        std::cerr << "Error: No input file specified\n";
        std::cerr << "Usage: stratos fmt <file.st> [options]\n";
        std::cerr << "       stratos fmt <directory> [options]\n";
        std::cerr << "Options:\n";
        std::cerr << "  -w, --write    Write formatted code back to file (in-place)\n";
        std::cerr << "  --check        Check if files are formatted (exit 1 if not)\n";
        std::cerr << "  -v, --verbose  Verbose output\n";
        return 1;
    }

    // Parse arguments
    for (int i = 2; i < argc; i++) {
        std::string arg = argv[i];
        if (arg == "-w" || arg == "--write") {
            writeToFile = true;
        } else if (arg == "--check") {
            checkOnly = true;
        } else if (arg == "-v" || arg == "--verbose") {
            verbose = true;
        } else {
            inputPaths.push_back(arg);
        }
    }

    if (inputPaths.empty()) {
        std::cerr << "Error: No input file specified\n";
        return 1;
    }

    if (writeToFile && checkOnly) {
        std::cerr << "Error: Cannot use --write and --check together\n";
        return 1;
    }

    int filesFormatted = 0;
    int filesChecked = 0;
    int filesNeedFormatting = 0;
    int filesFailed = 0; // files that could not be formatted (syntax error or formatter bug)

    auto formatFile = [&](const std::string& filePath) -> bool {
        if (verbose) {
            std::cout << "Processing: " << filePath << "\n";
        }

        // Read source file
        std::ifstream file(filePath);
        if (!file.is_open()) {
            std::cerr << "✗ Could not open file: " << filePath << "\n";
            return false;
        }

        std::stringstream buffer;
        buffer << file.rdbuf();
        std::string source = buffer.str();
        file.close();

        try {
            std::string formattedCode;
            bool isStuiFile = filePath.size() >= 5 &&
                filePath.substr(filePath.size() - 5) == ".stui";

            if (isStuiFile) {
                // STUI formatting pipeline
                stui::STUILexer stuiLexer(source, filePath);
                auto stuiTokens = stuiLexer.scanTokens();
                stui::STUIParser stuiParser(stuiTokens, filePath);
                auto stuiFile = stuiParser.parse();
                stui::STUIFormatter stuiFmt;
                formattedCode = stuiFmt.format(stuiFile);
            } else {
                // Standard .st formatting pipeline
                Lexer lexer(source, filePath);
                std::vector<Token> tokens = lexer.scanTokens();

                if (tokens.empty()) {
                    throw std::runtime_error("No tokens found in file");
                }

                Parser parser(tokens);
                std::vector<std::unique_ptr<Stmt>> statements;

                try {
                    statements = parser.parse();
                } catch (const std::exception& parseError) {
                    throw std::runtime_error(std::string("Parse error: ") + parseError.what());
                }
                if (parser.hadError()) {
                    // Formatting a partial AST would silently delete the statements that failed to parse
                    throw std::runtime_error("Syntax errors found; file left unchanged");
                }

                if (statements.empty()) {
                    throw std::runtime_error("No statements found (possible parse error)");
                }

                for (const auto& stmt : statements) {
                    if (!stmt) {
                        throw std::runtime_error("Invalid AST: null statement encountered (possible parse error)");
                    }
                }

                // The formatter lays out the source text itself (see Formatter.h); the parse
                // above only establishes that the file is valid Stratos.
                Formatter formatter;
                formattedCode = formatter.format(source);

                // Safety net: formatting may only change whitespace. If the formatted text
                // does not lex to the same token sequence as the source, the formatter has
                // dropped or rewritten code, and its output must never reach the file.
                Lexer checkLexer(formattedCode, filePath);
                std::vector<Token> formattedTokens = checkLexer.scanTokens();
                auto significant = [](const std::vector<Token>& all) {
                    std::vector<const Token*> out;
                    for (const auto& t : all) {
                        if (t.type == TokenType::DOC_COMMENT || t.type == TokenType::END_OF_FILE) continue;
                        out.push_back(&t);
                    }
                    return out;
                };
                auto before = significant(tokens);
                auto after = significant(formattedTokens);
                size_t i = 0;
                while (i < before.size() && i < after.size() &&
                       before[i]->type == after[i]->type && before[i]->lexeme == after[i]->lexeme) {
                    i++;
                }
                if (i != before.size() || i != after.size()) {
                    std::string where = i < before.size()
                        ? "line " + std::to_string(before[i]->line) + " near '" + before[i]->lexeme + "'"
                        : "end of file";
                    std::string got = i < after.size() ? "'" + after[i]->lexeme + "'" : "nothing";
                    throw std::runtime_error(
                        "formatter would change the program at " + where + " (it produced " + got +
                        "). This is a formatter bug; file left unchanged");
                }
                // The lexer discards ordinary comments, so they are invisible to the check
                // above and to the AST. Refuse rather than delete them.
                auto countComments = [](const std::string& text) {
                    size_t n = 0;
                    bool inString = false;
                    for (size_t k = 0; k + 1 < text.size(); k++) {
                        char c = text[k];
                        if (inString) {
                            if (c == '\\') k++;
                            else if (c == '"') inString = false;
                        } else if (c == '"') {
                            inString = true;
                        } else if (c == '/' && (text[k + 1] == '/' || text[k + 1] == '*')) {
                            n++;
                            k++;
                        }
                    }
                    return n;
                };
                if (countComments(formattedCode) < countComments(source)) {
                    throw std::runtime_error(
                        "formatter would delete comments. This is a formatter bug; file left unchanged");
                }
            }

            if (checkOnly) {
                // Check if formatted code differs from original
                if (formattedCode != source) {
                    std::cout << "✗ " << filePath << " is not formatted\n";
                    filesNeedFormatting++;
                    return false;
                } else {
                    if (verbose) {
                        std::cout << "✓ " << filePath << " is formatted\n";
                    }
                    filesChecked++;
                    return true;
                }
            } else if (writeToFile) {
                // Write formatted code back to file
                std::ofstream outFile(filePath);
                if (!outFile.is_open()) {
                    std::cerr << "✗ Could not write to file: " << filePath << "\n";
                    return false;
                }
                outFile << formattedCode;
                outFile.close();

                std::cout << "✓ Formatted: " << filePath << "\n";
                filesFormatted++;
                return true;
            } else {
                // Print formatted code to stdout
                std::cout << formattedCode;
                return true;
            }

        } catch (const std::exception& e) {
            std::cerr << "✗ Error formatting " << filePath << ": " << e.what() << "\n";
            filesFailed++;
            return false;
        }
    };

    // Process each input path
    for (const auto& inputPath : inputPaths) {
        if (fs::is_directory(inputPath)) {
            if (!checkOnly && !writeToFile) {
                std::cerr << "Error: Cannot print multiple files to stdout\n";
                std::cerr << "Use --write or --check when formatting directories\n";
                return 1;
            }

            if (verbose) {
                std::cout << "Formatting all .st files in: " << inputPath << "\n";
            }

            for (const auto& entry : fs::recursive_directory_iterator(inputPath)) {
                if (entry.path().extension() == ".st" || entry.path().extension() == ".stui") {
                    formatFile(entry.path().string());
                }
            }
        } else {
            // Single file
            formatFile(inputPath);
        }
    }

    // Print summary for --write or --check
    if (writeToFile && filesFormatted > 0) {
        std::cout << "\nFormatted " << filesFormatted << " file(s)\n";
    }

    if (checkOnly) {
        std::cout << "\n========================================\n";
        std::cout << "Format Check Summary\n";
        std::cout << "========================================\n";
        std::cout << "Files checked:       " << (filesChecked + filesNeedFormatting) << "\n";
        std::cout << "Already formatted:   " << filesChecked << "\n";
        std::cout << "Need formatting:     " << filesNeedFormatting << "\n";

        if (filesNeedFormatting > 0) {
            std::cout << "\nSome files are not formatted.\n";
            std::cout << "Run: stratos fmt <file> -w to format them\n";
            return 1;
        } else {
            std::cout << "\nAll files are formatted! ✓\n";
            return filesFailed > 0 ? 1 : 0;
        }
    }

    return filesFailed > 0 ? 1 : 0;
}

int handleCheck(int argc, char* argv[]) {
    // Parse arguments
    std::string inputPath;
    bool verbose = false;
    bool syntaxOnly = false;

    if (argc < 3) {
        std::cerr << "Error: No input file specified\n";
        std::cerr << "Usage: stratos check <file.st> [--syntax]\n";
        std::cerr << "       stratos check <directory>\n";
        return 1;
    }

    inputPath = argv[2];

    // Parse options
    for (int i = 3; i < argc; i++) {
        std::string arg = argv[i];
        if (arg == "-v" || arg == "--verbose") {
            verbose = true;
        } else if (arg == "--syntax") {
            syntaxOnly = true; // Lexer and parser only: for fragments that are not whole programs
        }
    }

    // Check if input is a directory
    if (fs::is_directory(inputPath)) {
        std::cout << "Checking all .st and .stui files in: " << inputPath << "\n";

        int totalFiles = 0;
        int successCount = 0;
        int failCount = 0;

        for (const auto& entry : fs::recursive_directory_iterator(inputPath)) {
            if (entry.path().extension() == ".stui" && !syntaxOnly) {
                // A STUI file: its syntax, and the semantic checks on the program it stands for
                totalFiles++;
                std::string filePath = entry.path().string();
                std::string program = "stratos", command = "check";
                char* stuiArgv[] = {program.data(), command.data(), filePath.data()};
                if (handleSTUI(3, stuiArgv) == 0) successCount++;
                else failCount++;
                continue;
            }
            if (entry.path().extension() == ".st") {
                totalFiles++;
                std::string filePath = entry.path().string();

                if (verbose) {
                    std::cout << "\n[" << totalFiles << "] Checking: " << filePath << "\n";
                }

                // Read source file
                std::ifstream file(filePath);
                if (!file.is_open()) {
                    std::cerr << "✗ Could not open file: " << filePath << "\n";
                    failCount++;
                    continue;
                }

                std::stringstream buffer;
                buffer << file.rdbuf();
                std::string source = buffer.str();

                try {
                    // Lexical Analysis
                    Lexer lexer(source, filePath);
                    std::vector<Token> tokens = lexer.scanTokens();
                    if (verbose) std::cout << "  ✓ Lexer OK (" << tokens.size() << " tokens)\n";

                    // Parsing
                    Parser parser(tokens);
                    std::vector<std::unique_ptr<Stmt>> statements = parser.parse();
                    if (parser.hadError()) {
                        std::cerr << "✗ " << filePath << ": Syntax errors found\n";
                        failCount++;
                        continue;
                    }
                    if (verbose) std::cout << "  ✓ Parser OK (" << statements.size() << " statements)\n";

                    // Semantic Analysis
                    SemanticAnalyzer analyzer;
                    if (!syntaxOnly && !analyzer.analyze(statements)) {
                        std::cerr << "✗ " << filePath << ": Semantic analysis failed\n";
                        failCount++;
                        continue;
                    }
                    if (verbose) std::cout << "  ✓ Semantics OK\n";

                    std::cout << "✓ " << filePath << "\n";
                    successCount++;

                } catch (const std::exception& e) {
                    std::cerr << "✗ " << filePath << ": " << e.what() << "\n";
                    failCount++;
                }
            }
        }

        std::cout << "\n========================================\n";
        std::cout << "Check Summary\n";
        std::cout << "========================================\n";
        std::cout << "Total files:    " << totalFiles << "\n";
        std::cout << "Passed:         " << successCount << "\n";
        std::cout << "Failed:         " << failCount << "\n";

        if (failCount == 0) {
            std::cout << "\nAll files passed! ✓\n";
            return 0;
        } else {
            std::cout << "\nSome files failed.\n";
            return 1;
        }
    }

    // Single file check
    if (verbose) {
        std::cout << "Checking: " << inputPath << "\n";
    }

    // Read source file
    std::ifstream file(inputPath);
    if (!file.is_open()) {
        std::cerr << "Error: Could not open file: " << inputPath << "\n";
        return 1;
    }

    std::stringstream buffer;
    buffer << file.rdbuf();
    std::string source = buffer.str();

    try {
        // Lexical Analysis
        Lexer lexer(source, inputPath);
        std::vector<Token> tokens = lexer.scanTokens();
        if (verbose) std::cout << "  ✓ Lexer OK (" << tokens.size() << " tokens)\n";

        // Parsing
        Parser parser(tokens);
        std::vector<std::unique_ptr<Stmt>> statements = parser.parse();
        if (parser.hadError()) {
            std::cerr << "✗ Syntax errors found\n";
            return 1;
        }
        if (verbose) std::cout << "  ✓ Parser OK (" << statements.size() << " statements)\n";

        // Semantic Analysis
        SemanticAnalyzer analyzer;
        if (!syntaxOnly && !analyzer.analyze(statements)) {
            std::cerr << "✗ Semantic analysis failed\n";
            return 1;
        }
        if (verbose) std::cout << "  ✓ Semantics OK\n";

        std::cout << "✓ " << inputPath << " is valid\n";
        return 0;

    } catch (const std::exception& e) {
        std::cerr << "✗ Error: " << e.what() << "\n";
        return 1;
    }
}

// ============================================================================
// MAIN
// ============================================================================

// Options may stand before or after the path: `stratos check --syntax file.st` and
// `stratos check file.st --syntax` are the same. The handlers expect the path first, so the
// arguments of a subcommand are put in that order: what is not an option, then the options
// (each with its value, if it takes one). Everything from `--` on belongs to the program
// that is run and stays where it is.
static std::vector<std::string> orderArguments(int argc, char* argv[]) {
    std::vector<std::string> all(argv, argv + argc);
    if (argc < 3) return all;
    const std::string command = all[1];
    static const std::unordered_map<std::string, std::unordered_set<std::string>> takesValue = {
        {"generate-ir", {"-o", "--output"}},
        {"compile", {"-o", "--output", "-t", "--target", "--opt"}},
        {"doc", {"-s", "--source", "-o", "--output", "-f", "--format", "-t", "--title"}},
    };
    static const std::unordered_set<std::string> commands = {
        "run", "build", "check", "fmt", "test", "get", "new", "doc", "compile", "generate-ir"};
    if (!commands.count(command)) return all;
    const std::unordered_set<std::string> none;
    auto known = takesValue.find(command);
    const auto& withValue = known == takesValue.end() ? none : known->second;

    std::vector<std::string> paths, options, rest;
    for (size_t i = 2; i < all.size(); ++i) {
        const std::string& arg = all[i];
        if (arg == "--") {
            rest.assign(all.begin() + static_cast<std::ptrdiff_t>(i), all.end());
            break;
        }
        if (arg.size() > 1 && arg[0] == '-') {
            options.push_back(arg);
            if (withValue.count(arg) && i + 1 < all.size()) options.push_back(all[++i]);
        } else {
            paths.push_back(arg);
        }
    }
    std::vector<std::string> ordered = {all[0], all[1]};
    ordered.insert(ordered.end(), paths.begin(), paths.end());
    ordered.insert(ordered.end(), options.begin(), options.end());
    ordered.insert(ordered.end(), rest.begin(), rest.end());
    return ordered;
}

int main(int argc, char* argv[]) {
    // Enable UTF-8 support on Windows console
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    setvbuf(stdout, nullptr, _IOFBF, 1000);
#endif

    // Initialize runtime systems
    NativeRegistry::getInstance().initializeStdlib();

    // An executable made by `stratos build` carries its program: run it
    {
        std::string self = ownExecutablePath();
        std::string payload;
        if (!self.empty() && readBundle(self, &payload, nullptr)) return runBundle(payload, argc, argv);
    }

    // From here on the arguments are stratos's own (a bundled program got its own as given)
    static std::vector<std::string> orderedArguments = orderArguments(argc, argv);
    static std::vector<char*> argumentPointers;
    for (auto& argument : orderedArguments) argumentPointers.push_back(argument.data());
    argumentPointers.push_back(nullptr);
    argc = static_cast<int>(orderedArguments.size());
    argv = argumentPointers.data();

    if (argc < 2) {
        std::cerr << "Error: No input file or command specified.\n\n";
        printHelp();
        return 1;
    }

    std::string command = argv[1];

    // Handle flags
    if (command == "--help" || command == "-h") {
        printHelp();
        return 0;
    }

    if (command == "--version") {
        printVersion();
        return 0;
    }

    // What this build can do, one "name yes|no" per line (for scripts: the examples suite
    // skips what needs a GUI when the build has none)
    if (command == "--features") {
#ifdef STRATOS_NO_GUI
        std::cout << "gui no\n";
#else
        std::cout << "gui yes\n";
#endif
        std::cout << "net " << (networkDisabled() ? "no" : "yes") << "\n";
        return 0;
    }

    // Handle subcommands
    if (command == "test") {
        return handleTest(argc, argv);
    }

    if (command == "build") {
        return handleBuild(argc, argv);
    }

    if (command == "run") {
        // Check if target is a .stui file
        if (argc > 2 && std::string(argv[2]).ends_with(".stui")) {
            return handleSTUI(argc, argv);
        }
        return handleRun(argc, argv);
    }

    if (command == "check") {
        // Check if target is a .stui file
        if (argc > 2 && std::string(argv[2]).ends_with(".stui")) {
            return handleSTUI(argc, argv);
        }
        return handleCheck(argc, argv);
    }

    if (command == "fmt") {
        return handleFmt(argc, argv);
    }

    if (command == "get") {
        return handleGet(argc, argv);
    }

    if (command == "new") {
        return handleNew(argc, argv);
    }

    if (command == "doc") {
        return handleDoc(argc, argv);
    }

    if (command == "generate-ir") {
        return handleGenerateIR(argc, argv);
    }

    // Route .stui files to STUI handler
    if (command.ends_with(".stui")) {
        return handleSTUI(argc, argv);
    }

    if (command == "compile" || command.ends_with(".st")) {
        // Check if the target file is .stui
        if (argc > 2) {
            std::string target = argv[2];
            if (target.ends_with(".stui")) {
                return handleSTUI(argc, argv);
            }
        }
        return handleCompile(argc, argv);
    }

    std::cerr << "Unknown command: " << command << "\n\n";
    printHelp();
    return 1;
}
