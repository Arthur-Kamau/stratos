#ifndef STRATOS_INTERPRETER_H
#define STRATOS_INTERPRETER_H

#include "stratos/AST.h"
#include "stratos/NativeRegistry.h"
#include "stratos/GarbageCollector.h"
#include "stratos/HttpServer.h"
#include "stratos/DebugEngine.h"
#include <any>
#include <optional>
#include <variant>
#include <string>
#include <fstream>
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <atomic>
#include <functional>
#include <condition_variable>
#include <memory>
#include <stdexcept>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <queue>
#include <functional>

namespace stratos {

// Class instance (object) representation
struct ClassInstance {
    std::string className;
    std::unordered_map<std::string, struct RuntimeValue> fields;
};

// Runtime value representation using std::variant for better performance and type safety
struct RuntimeValue {
    using ValueType = std::variant<
        std::monostate,                      // void
        int,                                 // int
        double,                              // double
        std::string,                         // string
        char,                                // char
        bool,                                // bool
        std::shared_ptr<ClassInstance>,      // object
        std::any                             // array (stores vector<string>, vector<int>, etc.)
    >;

    ValueType value;
    std::string type; // "int", "double", "string", "char", "bool", "void", "object", "array<T>"
    // For a plain enum value (an int, its ordinal): its name, "Color.Red", which is what
    // it prints as. Copies keep it; a value computed from it is a plain int.
    const std::string* enumLabel = nullptr;

    // Default constructor: void value
    RuntimeValue() : value(std::monostate{}), type("void") {}

    // Backward compatibility constructor (accepts std::any for migration)
    RuntimeValue(std::any val, std::string t) : type(t) {
        // Convert std::any to std::variant based on type string
        try {
            if (t == "int") {
                value = std::any_cast<int>(val);
            } else if (t == "double") {
                value = std::any_cast<double>(val);
            } else if (t == "string") {
                value = std::any_cast<std::string>(val);
            } else if (t == "char") {
                value = std::any_cast<char>(val);
            } else if (t == "bool") {
                value = std::any_cast<bool>(val);
            } else if (t == "object") {
                value = std::any_cast<std::shared_ptr<ClassInstance>>(val);
            } else if (t.starts_with("array")) {
                // For arrays, store the std::any directly
                value = val;
            } else if (t.starts_with("map")) {
                // For maps, store the std::any directly
                value = val;
            } else if (t == "function") {
                // For functions/closures, store the std::any directly
                value = val;
            } else if (t == "any") {
                // For any type, store the std::any directly
                value = val;
            } else if (t == "void") {
                value = std::monostate{};
            } else {
                value = std::monostate{};
            }
        } catch (const std::bad_any_cast& e) {
            // Failed to cast - set to void
            value = std::monostate{};
            type = "void";
        }
    }

    // Direct variant constructors for better performance
    RuntimeValue(int v) : value(v), type("int") {}
    RuntimeValue(double v) : value(v), type("double") {}
    RuntimeValue(const std::string& v) : value(v), type("string") {}
    RuntimeValue(const char* v) : value(std::string(v)), type("string") {}
    RuntimeValue(char v) : value(v), type("char") {}
    RuntimeValue(bool v) : value(v), type("bool") {}
    RuntimeValue(std::shared_ptr<ClassInstance> v) : value(v), type("object") {}

    // Helper methods to extract typed values with compile-time type safety
    int asInt() const {
        if (auto* v = std::get_if<int>(&value)) {
            return *v;
        }
        throw std::runtime_error("Type error: expected int, got " + type);
    }

    double asDouble() const {
        if (auto* v = std::get_if<double>(&value)) {
            return *v;
        }
        throw std::runtime_error("Type error: expected double, got " + type);
    }

    std::string asString() const {
        if (auto* v = std::get_if<std::string>(&value)) {
            return *v;
        }
        throw std::runtime_error("Type error: expected string, got " + type);
    }

    char asChar() const {
        if (auto* v = std::get_if<char>(&value)) {
            return *v;
        }
        throw std::runtime_error("Type error: expected char, got " + type);
    }

    bool asBool() const {
        if (auto* v = std::get_if<bool>(&value)) {
            return *v;
        }
        throw std::runtime_error("Type error: expected bool, got " + type);
    }

    std::shared_ptr<ClassInstance> asObject() const {
        if (auto* v = std::get_if<std::shared_ptr<ClassInstance>>(&value)) {
            if (!(*v)) {
                throw std::runtime_error("Null object reference");
            }
            return *v;
        }
        throw std::runtime_error("Type error: expected object, got " + type);
    }
};

// Exception for return statements
class ReturnException : public std::runtime_error {
public:
    RuntimeValue value;
    ReturnException(RuntimeValue val) : std::runtime_error("return"), value(val) {}
};

// Raised by `throw <expr>;` and caught by try/catch. Carries the thrown value.
class ThrowException : public std::runtime_error {
public:
    RuntimeValue value;
    explicit ThrowException(RuntimeValue val)
        : std::runtime_error(describe(val)), value(std::move(val)) {}

private:
    static std::string describe(const RuntimeValue& val) {
        if (auto* s = std::get_if<std::string>(&val.value)) return "Uncaught exception: " + *s;
        if (auto* i = std::get_if<int>(&val.value)) return "Uncaught exception: " + std::to_string(*i);
        if (auto* obj = std::get_if<std::shared_ptr<ClassInstance>>(&val.value)) {
            if (*obj) {
                auto it = (*obj)->fields.find("message");
                if (it != (*obj)->fields.end()) {
                    if (auto* msg = std::get_if<std::string>(&it->second.value)) {
                        return "Uncaught " + (*obj)->className + ": " + *msg;
                    }
                }
                return "Uncaught exception of type " + (*obj)->className;
            }
        }
        return "Uncaught exception";
    }
};

class BreakException : public std::runtime_error {
public:
    BreakException() : std::runtime_error("break") {}
};

class ContinueException : public std::runtime_error {
public:
    ContinueException() : std::runtime_error("continue") {}
};

// AST Interpreter - executes Stratos programs directly
class Interpreter : public ASTVisitor {
public:
    Interpreter();
    explicit Interpreter(const std::string& projectRoot);
    ~Interpreter();

    // Execute a program (takes ownership of statements)
    void execute(std::vector<std::unique_ptr<Stmt>>&& statements);

    // Cleanup after program execution (run GC, clear environments)
    void cleanup();

    // Call a function by name
    RuntimeValue callFunction(const std::string& name, const std::vector<RuntimeValue>& args);

    // HTTP handler execution (public for HttpServerManager access)
    void executeHttpChain(const std::vector<RuntimeValue>& middleware, const RuntimeValue* handler,
                          HttpRequestInternal& req, HttpResponseInternal& res);
    // Refuses (an error) when STRATOS_NO_NET=1: for anything that opens a socket or
    // resolves a name
    void requireNetAllowed(const std::string& function);
    void checkIntegerRange(const std::string& shown, const RuntimeValue& value, const std::string& type,
                           const std::string& where);
    // Enum name ("Color", and "module.Color" for one of a module) -> the names of its values by ordinal
    std::unordered_map<std::string, std::vector<const std::string*>> enumLabels;
    RuntimeValue labelEnumResult(const std::string& module, const std::string& function, RuntimeValue value);
    RuntimeValue nativeCall(const std::string& moduleName, const std::string& functionName,
                            const std::vector<RuntimeValue>& args);
    // The elements of an array value of any storage (false if it is not an array)
    static bool elementsOf(const RuntimeValue& value, std::vector<RuntimeValue>& out) { return arrayElements(value, out); }
    bool callMoreStdModule(const std::string& module, const std::string& function, const std::vector<RuntimeValue>& args);
    bool callMoreStdObjectMethod(const std::shared_ptr<ClassInstance>& instance, const std::string& method,
                                 const std::vector<RuntimeValue>& args);
    bool resolveIPv4(const std::string& host, int port, void* out, std::string& problem);
    bool waitForSocket(int fd, bool forWrite, long long timeoutMs);
    RuntimeValue openSocket(bool tcp, bool server, const std::string& host, int port, const std::string& what);
    RuntimeValue httpRequest(const std::string& method, const std::string& url, const std::string& body,
                             const std::unordered_map<std::string, std::any>& headers, long long timeoutMs);
    // Set by a std method that fills its first argument (Conn.read(buffer))
    std::optional<RuntimeValue> outArgument;

    // Debug engine integration
    void setDebugEngine(DebugEngine* engine);
    DebugEngine* getDebugEngine() const;

    // Visitor Implementation
    void visit(BinaryExpr& expr) override;
    void evaluateBinary(BinaryExpr& expr);
    void visit(UnaryExpr& expr) override;
    void visit(LiteralExpr& expr) override;
    void visit(VariableExpr& expr) override;
    void visit(CallExpr& expr) override;
    void visit(IndexExpr& expr) override;
    void visit(GroupingExpr& expr) override;
    void visit(CastExpr& expr) override; // Visit method for CastExpr
    void visit(AwaitExpr& expr) override; // Visit method for AwaitExpr
    void visit(MapLiteralExpr& expr) override; // Visit method for MapLiteralExpr
    void visit(ArrayLiteralExpr& expr) override; // Visit method for ArrayLiteralExpr
    void visit(LambdaExpr& expr) override; // Visit method for LambdaExpr
    void visit(StructInitExpr& expr) override; // Visit method for StructInitExpr
    void visit(WhenExpr& expr) override; // Visit method for WhenExpr
    void visit(InterpolatedStringExpr& expr) override; // Visit method for InterpolatedStringExpr

    void visit(VarDecl& stmt) override;
    void visit(FunctionDecl& stmt) override;
    void visit(ClassDecl& stmt) override;
    void visit(EnumDecl& stmt) override;
    void visit(TypeAliasDecl& stmt) override;
    void visit(PackageDecl& stmt) override;
    void visit(UseStmt& stmt) override;
    void visit(BlockStmt& stmt) override;
    void visit(ExpressionStmt& stmt) override;
    void visit(PrintStmt& stmt) override;
    void visit(IfStmt& stmt) override;
    void visit(WhileStmt& stmt) override;
    void visit(ForStmt& stmt) override;
    void visit(ReturnStmt& stmt) override;
    void visit(BreakStmt& stmt) override;
    void visit(ContinueStmt& stmt) override;
    void visit(DeferStmt& stmt) override;
    void visit(DestructuringDecl& stmt) override;
    void visit(SelectStmt& stmt) override;
    void visit(TryStmt& stmt) override;
    // The Stratos functions that were running when the error with this message was raised
    // on this thread ("  at name (file:line)" lines, innermost first); empty if unknown
    static std::string errorTraceFor(const std::string& what);

    void visit(ExpectExpr& expr) override;
    void visit(IfExpr& expr) override;
    void visit(ThrowExpr& expr) override;
    void visit(ElvisExpr& expr) override;
    void visit(SafeNavExpr& expr) override;
    void visit(SteppedRangeExpr& expr) override;
    void visit(GoStmt& stmt) override;

    // Runtime environment (variable storage) - public for Closure access
    struct Environment {
        std::unordered_map<std::string, RuntimeValue> variables;
        std::shared_ptr<Environment> parent = nullptr;

        void define(const std::string& name, RuntimeValue value) {
            variables[name] = value;
        }

        RuntimeValue get(const std::string& name) {
            if (variables.count(name)) {
                return variables[name];
            }
            if (parent) {
                return parent->get(name);
            }
            throw std::runtime_error("Undefined variable: " + name);
        }

        // Get a reference to a variable for in-place modification
        RuntimeValue& getRef(const std::string& name) {
            if (variables.count(name)) {
                return variables[name];
            }
            if (parent) {
                return parent->getRef(name);
            }
            throw std::runtime_error("Undefined variable: " + name);
        }

        // The variable's slot in this scope or an enclosing one, or nullptr
        RuntimeValue* find(const std::string& name) {
            for (Environment* env = this; env; env = env->parent.get()) {
                if (env->variables.empty()) continue; // a block that declares nothing: no hashing
                auto it = env->variables.find(name);
                if (it != env->variables.end()) return &it->second;
            }
            return nullptr;
        }

        void assign(const std::string& name, RuntimeValue value) {
            if (RuntimeValue* slot = find(name)) {
                *slot = std::move(value);
                return;
            }
            throw std::runtime_error("Undefined variable: " + name);
        }
    };

    // Closure for lambdas/first-class functions (public for GUI callback dispatch)
    struct Closure {
        std::vector<Token> params;
        Stmt* body; // Non-owning pointer to AST
        std::shared_ptr<Environment> env; // Captured environment (shared ownership)
        // A declared function used as a value (`val t = twice;`): its name, and the module
        // it was named in. For a bound method, moduleName holds the declaring class.
        std::string functionName;
        std::string moduleName;
        // A method read off an instance (`val f = obj.method;`)
        FunctionDecl* method = nullptr;
        std::shared_ptr<ClassInstance> receiver;
        // A function the runtime provides (the `next` handed to HTTP middleware)
        std::function<RuntimeValue(const std::vector<RuntimeValue>&)> native;
    };

    // Execute a closure with arguments (public for GUI callback dispatch)
    RuntimeValue executeCallback(const RuntimeValue& closureValue, const std::vector<RuntimeValue>& args);

private:
    // Current execution environment - shared ownership allows closures to
    // keep environments alive as long as needed
    std::shared_ptr<Environment> currentEnv;

    // Global environment kept alive for the interpreter's lifetime
    std::shared_ptr<Environment> globalEnv;

    // Function storage
    struct Function {
        std::vector<const Parameter*> parameters;
        std::string returnType;
        // LIFETIME: Non-owning reference to FunctionDecl::body (stored in AST)
        // SAFETY: The AST in mainStatements/moduleStatements keeps the referenced body alive
        // Valid as long as the owning FunctionDecl exists in mainStatements or moduleStatements
        // Uses std::optional<std::reference_wrapper<>> for safe non-owning semantics
        std::optional<std::reference_wrapper<std::unique_ptr<std::vector<std::unique_ptr<Stmt>>>>> body;
        bool isAsync = false;
        const std::string* file = nullptr; // Where it is declared (a token of the AST)
    };
    std::unordered_map<std::string, Function> functions;


    // Class storage
    struct Class {
        std::string name;
        std::string moduleName;  // Module this class belongs to (for native function resolution)
        std::string superclassName; // First declared parent ("" if none)
        std::vector<std::string> parentNames; // Superclass and interfaces, as written
        bool isStruct = false;      // Declared with `struct`: compared and printed by content
        // LIFETIME: Non-owning reference to ClassDecl::methods (stored in AST)
        // SAFETY: The AST in mainStatements/moduleStatements keeps the referenced methods alive
        // Valid as long as the owning ClassDecl exists in mainStatements or moduleStatements
        // Uses std::optional<std::reference_wrapper<>> for safe non-owning semantics
        std::optional<std::reference_wrapper<std::vector<std::unique_ptr<Stmt>>>> methods;
    };
    std::unordered_map<std::string, Class> classes;
    std::unordered_set<std::string> programFunctions; // Functions the program itself declares (not a module)

    // Storage for parsed module statements to keep them alive
    std::vector<std::vector<std::unique_ptr<Stmt>>> moduleStatements;

    // Storage for main file statements to keep them alive
    std::vector<std::unique_ptr<Stmt>> mainStatements;

    // Module function registry: moduleName -> functionName -> FunctionDecl reference
    // LIFETIME: Non-owning references to FunctionDecl nodes in moduleStatements
    // SAFETY: The AST in moduleStatements vector keeps FunctionDecl objects alive
    // Valid as long as moduleStatements is not cleared (guaranteed during execution)
    // Uses std::reference_wrapper instead of raw pointers for safer semantics
    std::unordered_map<std::string, std::unordered_map<std::string, std::reference_wrapper<FunctionDecl>>> moduleFunctions;

    // Names each module declares with val/var at its top level (module.NAME reads them)
    std::unordered_map<std::string, std::unordered_set<std::string>> moduleVariables;

    // Track which module we're currently loading
    std::string currentModuleName;

    // Track which module function is currently executing (for recursive calls)
    std::string currentExecutingModule;

    // Project root directory for module resolution
    std::string projectRoot;

    // Result of last expression evaluation
    RuntimeValue lastValue;

    // Garbage collector for cycle detection
    GarbageCollector gc;

    // Deferred statements (Go-style defer). Each function call runs the entries it
    // added (those above the size recorded at entry) when it exits.
    std::vector<std::pair<Stmt*, std::shared_ptr<Environment>>> deferredStatements;
    void runDeferred(size_t base, std::shared_ptr<Environment> frameEnv);

    // Enum variants that carry a payload: "Color.Custom" -> field names
    struct EnumVariant {
        std::string enumName;
        std::string variantName;
        int ordinal = 0;
        std::vector<std::string> fieldNames;
    };
    std::unordered_map<std::string, EnumVariant> enumVariants;

    std::thread::id mainThreadId = std::this_thread::get_id();
    bool isChannelValue(const RuntimeValue& value);
    RuntimeValue applyBinaryOperator(TokenType op, RuntimeValue left, RuntimeValue right);
    void assignTo(Expr* target, const RuntimeValue& value);
    void storeElement(RuntimeValue& container, const RuntimeValue& index, const RuntimeValue& value);
    void indexInto(RuntimeValue& arrayValue, const RuntimeValue& indexValue);
    bool runReturning(Stmt* stmt, RuntimeValue& result);
    bool callOnArrayInPlace(VariableExpr& receiver, const std::string& method, CallExpr& expr);
    bool whenConditionMatches(Expr* condExpr, const RuntimeValue& subject, bool hasSubject);
    using PatternBindings = std::vector<std::pair<std::string, RuntimeValue>>;
    // Returns true if `pattern` is a destructuring pattern; `matched` says whether it fits.
    bool matchPattern(Expr* pattern, const RuntimeValue& subject, bool allowBareName,
                      PatternBindings& bindings, bool& matched);
    static RuntimeValue makeOptional(bool hasValue, const RuntimeValue& value);
    static bool hasIntKeys(const RuntimeValue& map);
    static RuntimeValue mapKey(const RuntimeValue& map, const std::string& key);
    static RuntimeValue makeResult(bool isOk, const RuntimeValue& payload);
    static bool isNoneValue(const RuntimeValue& value);
    static bool unwrapPresent(RuntimeValue& subject);
    bool callsSuperConstructor(FunctionDecl* constructor);
    std::unordered_map<const FunctionDecl*, bool> superCallingConstructors;
    static void seeThroughOptional(RuntimeValue& receiver, const std::string& member);
    bool valuesEqual(const RuntimeValue& a, const RuntimeValue& b, int depth = 0);
    bool comparesByContent(const std::string& className);
    bool valueIsType(const RuntimeValue& value, const std::string& typeName);
    void storeReceiver(Expr* receiver, const RuntimeValue& value);
    bool callArrayMethod(RuntimeValue& receiver, const std::string& method,
                         const std::vector<RuntimeValue>& args, bool& mutated);
    bool callMapMethod(RuntimeValue& receiver, const std::string& method,
                       const std::vector<RuntimeValue>& args, bool& mutated);
    std::vector<RuntimeValue> evaluateArguments(CallExpr& expr);
    std::string stringify(const RuntimeValue& value, bool nested = false, int depth = 0);
    static bool arrayElements(const RuntimeValue& value, std::vector<RuntimeValue>& out);
    static int arraySize(const RuntimeValue& value);
    static RuntimeValue makeArray(const std::vector<RuntimeValue>& elements, const std::string& typeHint = "");
    static bool mapEntries(const RuntimeValue& value, std::vector<std::pair<std::string, RuntimeValue>>& out);
    std::vector<std::string> declaredFields(const std::string& className);
    std::vector<std::string> lineage(const std::string& className);
    FunctionDecl* findMethod(const std::string& className, const std::string& methodName,
                             std::string* owner = nullptr);
    RuntimeValue callMethod(const std::shared_ptr<ClassInstance>& instance, FunctionDecl* method,
                            const std::string& ownerClass, const std::vector<RuntimeValue>& args);
    void bindParameters(const std::vector<const Parameter*>& parameters,
                        const std::vector<RuntimeValue>& args, const std::string& what);
    // Named arguments of the call being dispatched (`f(a: 1)`), taken by bindParameters
    std::vector<std::pair<std::string, RuntimeValue>> pendingNamedArgs;

    // Thread management (see "Threads" in Interpreter.cpp). interpreterMutex is held by
    // the one thread that is interpreting; everything below it is guarded by it.
    mutable std::mutex interpreterMutex;
    std::condition_variable interpreterChanged;      // something a blocked thread waits for changed
    std::atomic<std::thread::id> lockHolder{};
    std::atomic<int> lockWaiters{0};                 // threads waiting in lockInterpreter()
    std::atomic<unsigned long> lockSwitches{0};      // times the lock was taken
    std::atomic<int> unmanagedThreads{0};            // worker pool and pipeline threads alive
    std::vector<std::thread> goroutines;
    int managedThreads = 1;                          // main thread + goroutines not yet ended
    int liveGoroutines = 0;
    bool shuttingDown = false;
    bool mainFinishing = false;
    bool deadlockDetected = false;

    // What a thread sets aside while another one interprets
    struct ThreadState {
        std::shared_ptr<Environment> env;
        RuntimeValue lastValue;
        std::vector<std::pair<Stmt*, std::shared_ptr<Environment>>> deferred;
        std::string executingModule;
        std::vector<std::pair<std::string, RuntimeValue>> namedArgs;
    };
    std::vector<ThreadState*> parkedStates;                  // also GC roots
    std::vector<const std::function<bool()>*> waiters;       // conditions of blocked threads

    struct ForeignTurn {
        Interpreter& interp;
        bool took;
        explicit ForeignTurn(Interpreter& interp);
        ~ForeignTurn();
    };
    bool holdsInterpreterLock() const;
    void lockInterpreter();
    void unlockInterpreter();
    void parkThreadState(ThreadState& state);
    void resumeThreadState(ThreadState& state);
    void runUnlocked(const std::function<void()>& blocking);
    void yieldInterpreter();
    void checkAllBlocked();
    void waitUntil(const std::function<bool()>& ready, const std::string& what);
    void channelSend(const std::shared_ptr<ClassInstance>& channel, const RuntimeValue& value);
    void channelClose(const std::shared_ptr<ClassInstance>& channel);
    RuntimeValue channelReceive(const std::shared_ptr<ClassInstance>& channel);
    std::shared_ptr<Environment> snapshotScope();

    // Worker pool support
    struct WorkerPool {
        std::vector<std::thread> workers;
        std::queue<RuntimeValue> jobQueue;
        std::shared_ptr<ClassInstance> resultsChannel;
        std::mutex poolMutex;
        std::condition_variable jobAvailable;
        std::condition_variable jobDone;
        bool closed = false;
        int activeWorkers = 0;
    };
    std::vector<std::shared_ptr<WorkerPool>> workerPools;

    // Helper methods
    void enterScope();
    void exitScope();

    // GC helper methods
    void collectRoots(std::vector<RuntimeValue>& roots);
    void maybeCollectGarbage();

    RuntimeValue evaluateNativeCall(const std::string& moduleName,
                                    const std::string& functionName,
                                    const std::vector<RuntimeValue>& args);

    RuntimeValue callModuleFunction(const std::string& moduleName,
                                    const std::string& functionName,
                                    const std::vector<RuntimeValue>& args,
                                    FunctionDecl* funcDecl);

    RuntimeValue instantiateClass(const std::string& className, const std::vector<RuntimeValue>& args);

    // Concurrency support
    void spawnGoroutine(const RuntimeValue& closureValue);

    // Tasks: a started async function and the Future that stands for it
    struct TaskState {
        bool started = false;
        bool done = false;
        bool failed = false;
        bool thrown = false;      // failed with a thrown value (in `value`), not a runtime error
        bool observed = false;
        RuntimeValue value;
        std::string errorText;
        std::vector<RuntimeValue> roots;
        std::weak_ptr<ClassInstance> future;
        bool counted = false;     // the program waits for it before it exits
        std::weak_ptr<TaskState> parent; // the task that started it
    };
    // The loser of a race or a task that ran out of time: the program no longer waits
    // for it (nor for the tasks it started), and its failure is not reported
    void abandonTask(const std::shared_ptr<TaskState>& state);
    std::unordered_map<int, std::shared_ptr<TaskState>> tasks;
    std::vector<std::thread::id> finishedTaskThreads;
    int nextTaskId = 1;
    bool asyncDirect = false; // The next call of an async function runs its body (set by its task)
    std::shared_ptr<TaskState> taskOf(const RuntimeValue& value);
    RuntimeValue spawnTask(std::function<RuntimeValue()> body, std::vector<RuntimeValue> keep, bool daemon = false);
    RuntimeValue awaitTask(const RuntimeValue& value);
    void reportLostFailure(TaskState& state);
    RuntimeValue toTask(const RuntimeValue& item);
    bool callFutureMethod(const RuntimeValue& future, const std::string& method, const std::vector<RuntimeValue>& args);
    bool callAsyncModule(const std::string& function, const std::vector<RuntimeValue>& args);
    RuntimeValue timeAfter(const RuntimeValue& duration);

    // std modules implemented here: time, synchronisation, files, processes, JsonValue
    bool callStdModule(const std::string& module, const std::string& function, const std::vector<RuntimeValue>& args);
    bool callStdObjectMethod(const std::shared_ptr<ClassInstance>& instance, const std::string& method,
                             const std::vector<RuntimeValue>& args);
    long long durationMillis(const RuntimeValue& value, const std::string& what);
    std::string bytesOf(const RuntimeValue& value, const std::string& what);
    bool sleepSliced(long long ms, const std::function<bool()>& stopped);
    void sleepFor(long long ms);
    RuntimeValue startTimer(long long ms, bool repeat, const std::shared_ptr<ClassInstance>& owner);
    void dispatchSignals();
    std::unordered_map<int, RuntimeValue> signalHandlers;
    std::unordered_map<int, std::shared_ptr<std::fstream>> openFiles;
    int nextFileHandle = 1;
    RuntimeValue createWorkerPool(int numWorkers, const RuntimeValue& workerFunc);
    RuntimeValue createPipeline(const RuntimeValue& inputChannel, const std::vector<RuntimeValue>& stages);
    void joinAllGoroutines();

    bool isTruthy(const RuntimeValue& value);

    void error(const std::string& message);

    // Debug engine (non-owning, managed by main.cpp)
    DebugEngine* debugEngine_ = nullptr;

    // Check debug breakpoint before executing a statement
    void checkDebugBreak(const std::string& file, int line);
};

} // namespace stratos

#endif // STRATOS_INTERPRETER_H
