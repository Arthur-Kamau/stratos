#pragma once

#include <cstdlib>
#include <functional>
#include <string>
#include <unordered_map>
#include <vector>
#include <any>
#include <memory>

namespace stratos {

// STRATOS_NO_NET=1 turns off everything that opens a socket or resolves a name
inline bool networkDisabled() {
    const char* flag = std::getenv("STRATOS_NO_NET");
    return flag && std::string(flag) == "1";
}

// Forward declarations
class Value;

// The one text form of a floating-point number, shared by println, interpolation,
// concatenation, `as string`, printf and the std natives: up to six significant
// digits with no trailing zeros (2.5, 0.333333, 1e+21), as `std::cout << double` prints.
std::string formatDouble(double value);

// Strings are UTF-8; lengths and indices count characters (code points), not bytes.
// The characters of `text`, each as its own string.
std::vector<std::string> utf8Chars(const std::string& text);
// Number of characters in `text`.
int utf8Length(const std::string& text);
// The character at `index`; false if the index is out of range.
bool utf8CharAt(const std::string& text, int index, std::string& out);
// Byte offset of the character at `index` (text.size() for index == length, or beyond).
size_t utf8Offset(const std::string& text, int index);

// Native function signature - takes vector of values, returns a value
using NativeFunction = std::function<std::any(const std::vector<std::any>&)>;

/**
 * Type signature for a native function
 */
struct FunctionSignature {
    std::vector<std::string> paramTypes;  // Parameter types (e.g., "int", "double", "string")
    std::string returnType;               // Return type
};

/**
 * Registry for native (C++) functions that can be called from Stratos code
 */
class NativeRegistry {
public:
    static NativeRegistry& getInstance();

    // The program's own command-line arguments (os.args()): what follows `--` in
    // `stratos run file.st -- a b`, or every argument of a built executable
    static void setProgramArgs(const std::vector<std::string>& args);
    static const std::vector<std::string>& programArgs();

    // Register a native function with its implementation
    void registerFunction(const std::string& moduleName, const std::string& functionName, NativeFunction func);

    // Register a native function with type signature
    void registerFunction(const std::string& moduleName, const std::string& functionName,
                         NativeFunction func, const FunctionSignature& signature);

    // Check if a function is native
    bool isNative(const std::string& moduleName, const std::string& functionName) const;
    // Whether an implementation is registered under exactly this name
    bool isRegistered(const std::string& moduleName, const std::string& functionName) const {
        return functions_.find(getQualifiedName(moduleName, functionName)) != functions_.end();
    }

    // Check if a module exists (has any registered functions)
    bool hasModule(const std::string& moduleName) const;

    // Get a native function
    NativeFunction getFunction(const std::string& moduleName, const std::string& functionName) const;

    // Get function type signature
    FunctionSignature getSignature(const std::string& moduleName, const std::string& functionName) const;

    // Check if signature exists
    bool hasSignature(const std::string& moduleName, const std::string& functionName) const;

    // Get fully qualified name
    std::string getQualifiedName(const std::string& moduleName, const std::string& functionName) const;

    // Initialize all standard library native functions
    void initializeStdlib();

private:
    NativeRegistry() = default;
    std::unordered_map<std::string, NativeFunction> functions_;
    std::unordered_map<std::string, FunctionSignature> signatures_;

    // Module initialization functions
    void initPrelude();      // Auto-imported functions
    void initMath();
    void initStrings();
    void initConvert();      // Number/type conversions
    void initIO();
    void initLog();
    void initTime();
    void initCollections();
    void initJSON();
    void initBase64();
    void initCSV();
    void initConcurrent();
    void initAsync();
    void initNet();
    void initHTTP();
    void initOS();
    void initExtras();
    void initCrypto();
    void initZip();
    void initTesting();
    void initFFI();
    void initWebSocket();
    void initTerminal();
    void initRegex();
    void initYAML();
    void initSQLite();
    void initPostgreSQL();
    void initMySQL();
    void initRedis();
    void initXML();
    void initTemplate();
    void initGui();
    void initReactive(); // The gui natives that need no display
    void initAnimation();

};

// Helper macros for registering native functions
#define REGISTER_NATIVE(module, name, func) \
    registerFunction(#module, #name, func)

#define NATIVE_FUNCTION(name) \
    std::any name(const std::vector<std::any>& args)

} // namespace stratos
