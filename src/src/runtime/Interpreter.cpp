#include <limits>
#include "stratos/Interpreter.h"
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

void Interpreter::error(const std::string& message) {
    throw std::runtime_error("Runtime error: " + message);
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

void Interpreter::visit(BinaryExpr& expr) {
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

                // Try to look up the enum value
                try {
                    lastValue = currentEnv->get(fullName);
                    return;
                } catch (...) {
                    // Not an enum value, continue to evaluate normally
                }
            }
        }

        // Evaluate left side for other DOT access patterns
        expr.left->accept(*this);
        RuntimeValue left = lastValue;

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
            try {
                held = currentEnv->get(name->name.lexeme);
                isVariable = true;
            } catch (const std::runtime_error&) {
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
    RuntimeValue right = lastValue;
   // std::cerr << "[DEBUG] Right side evaluated, type=" << right.type << std::endl;

    lastValue = applyBinaryOperator(expr.op.type, left, right);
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
        if (index.type != "string") error("Map key must be a string, got " + index.type);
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
static bool isWideInt(const RuntimeValue& v) {
    if (v.type != "i64") return false;
    auto* anyPtr = std::get_if<std::any>(&v.value);
    return anyPtr && anyPtr->type() == typeid(long long);
}

static long long wideIntOf(const RuntimeValue& v) {
    if (auto* i = std::get_if<int>(&v.value)) return *i;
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

RuntimeValue Interpreter::applyBinaryOperator(TokenType op, RuntimeValue left, RuntimeValue right) {
    // 64-bit integer arithmetic, when either operand is too large for an int
    if (isWideInt(left) || isWideInt(right)) {
        bool leftInt = isWideInt(left) || std::holds_alternative<int>(left.value);
        bool rightInt = isWideInt(right) || std::holds_alternative<int>(right.value);
        if (leftInt && rightInt) {
            long long a = wideIntOf(left), b = wideIntOf(right);
            switch (op) {
                case TokenType::PLUS: lastValue = makeInteger(a + b); return lastValue;
                case TokenType::MINUS: lastValue = makeInteger(a - b); return lastValue;
                case TokenType::STAR: lastValue = makeInteger(a * b); return lastValue;
                case TokenType::SLASH:
                    if (b == 0) error("Division by zero");
                    lastValue = makeInteger(a / b); return lastValue;
                case TokenType::PERCENT:
                    if (b == 0) error("Division by zero (modulo)");
                    lastValue = makeInteger(a % b); return lastValue;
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
            if (isWideInt(left) && right.type == "double") left = RuntimeValue(static_cast<double>(wideIntOf(left)));
            if (isWideInt(right) && left.type == "double") right = RuntimeValue(static_cast<double>(wideIntOf(right)));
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
            } else if (left.type == "string" || right.type == "string") {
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
            } else {
                throw std::runtime_error("Modulo operator requires integer operands");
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
            literal->value.size() <= 18 &&
            std::all_of(literal->value.begin(), literal->value.end(),
                        [](unsigned char c) { return std::isdigit(c) != 0; })) {
            lastValue = makeInteger(-std::stoll(literal->value));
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
                lastValue = makeInteger(-wideIntOf(operand));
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
            try {
                if (isFloatLiteral(expr.value)) {
                    lastValue = RuntimeValue(std::any(parseFloatLiteral(expr.value)), "double");
                } else if (expr.value.size() >= 10 && expr.value.size() <= 18 &&
                           std::all_of(expr.value.begin(), expr.value.end(),
                                       [](unsigned char c) { return std::isdigit(c) != 0; })) {
                    // May be too large for an int: a 64-bit integer then
                    lastValue = makeInteger(std::stoll(expr.value));
                } else {
                    lastValue = RuntimeValue(std::any(parseIntLiteral(expr.value)), "int");
                }
            } catch (const std::out_of_range&) {
                error("Number literal out of range: " + expr.value);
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
            if (cls == classes.end() || cls->second.superclassName.empty()) {
                error("'super' used in class " + owner->asString() + ", which has no superclass");
            }
            std::shared_ptr<ClassInstance> instance = self->asObject();
            std::string parent = cls->second.superclassName;
            std::vector<RuntimeValue> args = evaluateArguments(expr);
            std::string definedIn;
            FunctionDecl* target = findMethod(parent, member, &definedIn);
            if (!target) {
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

    // Parser-generated intrinsics
    if (auto* intrinsic = dynamic_cast<VariableExpr*>(expr.callee.get())) {
        const std::string& iname = intrinsic->name.lexeme;
        if (iname == "__if_expr" && expr.arguments.size() == 3) {
            // `if (c) a else b` and `c ? a : b`: only the selected branch is evaluated
            expr.arguments[0]->accept(*this);
            bool cond = isTruthy(lastValue);
            expr.arguments[cond ? 1 : 2]->accept(*this);
            return;
        }
        if ((iname == "__elvis" || iname == "__safe_nav") && expr.arguments.size() == 2) {
            // a ?: b   and   a?.member (the second argument is `(it) => it.member`)
            expr.arguments[0]->accept(*this);
            RuntimeValue subject = lastValue;
            bool hasValue = !isNoneValue(subject);
            if (hasValue && subject.type == "object") {
                // Some(x) stands for x
                auto instance = subject.asObject();
                if (instance && (instance->className == "Optional" || instance->className.rfind("Optional<", 0) == 0)) {
                    subject = instance->fields["value"];
                }
            }
            if (iname == "__elvis") {
                if (hasValue) {
                    lastValue = subject;
                } else {
                    expr.arguments[1]->accept(*this);
                }
            } else if (hasValue) {
                expr.arguments[1]->accept(*this);
                lastValue = executeCallback(lastValue, {subject});
            } else {
                lastValue = RuntimeValue();
            }
            return;
        }
        if (iname == "__throw" && expr.arguments.size() == 1) {
            expr.arguments[0]->accept(*this);
            throw ThrowException(lastValue);
        }
        if (iname == "__go" && expr.arguments.size() == 1) {
            expr.arguments[0]->accept(*this);
            if (lastValue.type != "function") {
                error("'go' requires a function call or function value");
            }
            // `go f(a, b);` : the call sees its arguments as they are now
            if (auto* thunk = dynamic_cast<LambdaExpr*>(expr.arguments[0].get()); thunk && thunk->spawnsCall) {
                auto closure = std::make_shared<Closure>(
                    *std::any_cast<std::shared_ptr<Closure>>(std::get<std::any>(lastValue.value)));
                closure->env = snapshotScope();
                lastValue = RuntimeValue(std::any(closure), "function");
            }
            spawnGoroutine(lastValue);
            lastValue = RuntimeValue();
            return;
        }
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
                if (n == "Result" || n == "Optional") {
                    try {
                        currentEnv->get(n);
                    } catch (const std::runtime_error&) {
                        isStaticType = true;
                    }
                }
            }
            if (!isStaticType) {
                binExpr->left->accept(*this);
                leftValue = lastValue;
            }

            if (auto* rightVar = dynamic_cast<VariableExpr*>(binExpr->right.get())) {
                std::string methodName = rightVar->name.lexeme;

                // Evaluate arguments
                std::vector<RuntimeValue> args = evaluateArguments(expr);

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
                        if (methodName == "ok") {
                            // Return the isOk flag
                            lastValue = instance->fields["isOk"];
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

                        if (methodName == "listen") {
                            int port = 8080;  // Default port
                            if (!args.empty()) {
                                if (args[0].type == "int") {
                                    port = args[0].asInt();
                                } else if (args[0].type == "double") {
                                    port = static_cast<int>(args[0].asDouble());
                                }
                            }

                            std::cout << "Server listening on port " << port << std::endl;

                            // Start server (this will block in current implementation)
                            // Goroutines keep running while the server waits for
                            // requests; each handler takes the interpreter for its turn
                            bool success = false;
                            runUnlocked([&]() { success = mgr.startServer(serverId, port, this); });
                            lastValue = RuntimeValue(success);
                            return;
                        } else if (methodName == "stop") {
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
    // What first()/last() give for an empty array: the element type's zero value
    auto emptyElement = [&]() {
        if (receiver.type == "array<string>") return RuntimeValue(std::string(""));
        if (receiver.type == "array<int>") return RuntimeValue(0);
        if (receiver.type == "array<double>") return RuntimeValue(0.0);
        if (receiver.type == "array<bool>") return RuntimeValue(false);
        return RuntimeValue();
    };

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
            items.push_back(method == "keys" ? RuntimeValue(entry.first) : entry.second);
        }
        lastValue = makeArray(items, method == "keys" || stringMap ? "array<string>" : intMap ? "array<int>" : "array<any>");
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
        // Walk declared superclasses
        std::string current = cls;
        for (int depth = 0; depth < 64 && classes.count(current); ++depth) {
            const std::string& parent = classes[current].superclassName;
            if (parent.empty()) break;
            if (parent == baseName || parent == shortName) return true;
            current = parent;
        }
    }
    return false;
}

void Interpreter::visit(IndexExpr& expr) {
    // Evaluate the object being indexed
    expr.object->accept(*this);
    RuntimeValue arrayValue = lastValue;

    // Evaluate the index
    expr.index->accept(*this);
    RuntimeValue indexValue = lastValue;

    indexInto(arrayValue, indexValue);
}

// Reads container[index] into lastValue.
void Interpreter::indexInto(RuntimeValue arrayValue, RuntimeValue indexValue) {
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
                    // Sized integers share the interpreter's int representation
                    if (sourceValue.type == "int") lastValue = sourceValue;
                    else if (sourceValue.type == "double") lastValue = RuntimeValue(static_cast<int>(sourceValue.asDouble()));
                    else if (sourceValue.type == "bool") lastValue = RuntimeValue(static_cast<int>(sourceValue.asBool()));
                    else if (sourceValue.type == "char") lastValue = RuntimeValue(static_cast<int>(sourceValue.asChar()));
                    else error("Cannot cast " + sourceValue.type + " to " + target + ".");
                } else if (target == "any") {
                    lastValue = sourceValue;
                } else {
                    error("Unsupported target type for cast: " + expr.typeToken.lexeme);
                }
                break;
            }
        }
    } catch (const std::runtime_error&) {
        if (expr.isSafe) {
            // Return None (void) for failed safe casts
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
    lastValue = RuntimeValue(std::any(mapData), "map<string,any>");
}

void Interpreter::visit(ArrayLiteralExpr& expr) {
    // Collect element values and determine array type
    std::string elementType = "any";

    // Evaluate first element to determine type
    if (!expr.elements.empty()) {
        expr.elements[0]->accept(*this);
        elementType = lastValue.type;
    }

    // Build appropriate typed array
    if (elementType == "string") {
        std::vector<std::string> arrayData;
        for (const auto& element : expr.elements) {
            element->accept(*this);
            if (std::holds_alternative<std::string>(lastValue.value)) {
                arrayData.push_back(std::get<std::string>(lastValue.value));
            } else {
                error("Array elements must be of the same type (expected: string, got: " + lastValue.type + ")");
                return;
            }
        }
        lastValue = RuntimeValue(std::any(arrayData), "array<string>");
    } else if (elementType == "int") {
        std::vector<int> arrayData;
        for (const auto& element : expr.elements) {
            element->accept(*this);
            if (std::holds_alternative<int>(lastValue.value)) {
                arrayData.push_back(std::get<int>(lastValue.value));
            } else {
                error("Array elements must be of the same type (expected: int, got: " + lastValue.type + ")");
                return;
            }
        }
        lastValue = RuntimeValue(std::any(arrayData), "array<int>");
    } else if (elementType == "double") {
        std::vector<double> arrayData;
        for (const auto& element : expr.elements) {
            element->accept(*this);
            if (std::holds_alternative<double>(lastValue.value)) {
                arrayData.push_back(std::get<double>(lastValue.value));
            } else {
                error("Array elements must be of the same type (expected: double, got: " + lastValue.type + ")");
                return;
            }
        }
        lastValue = RuntimeValue(std::any(arrayData), "array<double>");
    } else if (elementType == "bool") {
        std::vector<bool> arrayData;
        for (const auto& element : expr.elements) {
            element->accept(*this);
            if (std::holds_alternative<bool>(lastValue.value)) {
                arrayData.push_back(std::get<bool>(lastValue.value));
            } else {
                error("Array elements must be of the same type (expected: bool, got: " + lastValue.type + ")");
                return;
            }
        }
        lastValue = RuntimeValue(std::any(arrayData), "array<bool>");
    } else {
        // Generic array for other types
        std::vector<RuntimeValue> arrayData;
        for (const auto& element : expr.elements) {
            element->accept(*this);
            arrayData.push_back(lastValue);
        }
        lastValue = RuntimeValue(std::any(arrayData), "array<" + elementType + ">");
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
    std::sort(out.begin(), out.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    return true;
}

// Field names of a class or struct in declaration order, inherited fields first.
std::vector<std::string> Interpreter::declaredFields(const std::string& className) {
    std::vector<std::string> chain;
    std::string current = className;
    for (int depth = 0; depth < 64 && classes.count(current); ++depth) {
        chain.push_back(current);
        current = classes[current].superclassName;
        if (current.empty()) break;
    }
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
    if (auto* i = std::get_if<int>(&v.value)) return std::to_string(*i);
    if (auto* d = std::get_if<double>(&v.value)) return formatDouble(*d);
    if (auto* b = std::get_if<bool>(&v.value)) return *b ? "true" : "false";
    if (auto* c = std::get_if<char>(&v.value)) return std::string(1, *c);
    if (std::holds_alternative<std::monostate>(v.value)) {
        return v.type == "module" ? "<module>" : "None";
    }
    if (isWideInt(v)) return std::to_string(wideIntOf(v));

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
                out += "\"" + entries[i].first + "\": " + stringify(entries[i].second, true, depth + 1);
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
        return isWideInt(a) && isWideInt(b) && wideIntOf(a) == wideIntOf(b);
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

// Finds `methodName` in a class or the nearest ancestor that defines it (with a body).
FunctionDecl* Interpreter::findMethod(const std::string& className, const std::string& methodName,
                                      std::string* owner) {
    std::string current = className;
    for (int depth = 0; depth < 64 && !current.empty(); ++depth) {
        auto cls = classes.find(current);
        if (cls == classes.end()) return nullptr;
        if (cls->second.methods) {
            for (const auto& member : cls->second.methods->get()) {
                auto* funcDecl = dynamic_cast<FunctionDecl*>(member.get());
                if (funcDecl && funcDecl->body && funcDecl->name.lexeme == methodName) {
                    if (owner) *owner = current;
                    return funcDecl;
                }
            }
        }
        current = cls->second.superclassName;
    }
    return nullptr;
}

// Runs a method (or constructor) body with `this` bound to `instance`. `ownerClass` is
// the class that declares the method, which is where `super` starts looking from.
RuntimeValue Interpreter::callMethod(const std::shared_ptr<ClassInstance>& instance, FunctionDecl* method,
                                     const std::string& ownerClass, const std::vector<RuntimeValue>& args) {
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
        try {
            if (method->body) {
                for (const auto& stmt : *method->body) {
                    if (stmt) stmt->accept(*this);
                }
            }
            result = RuntimeValue(std::any(), "void");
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
            try {
                currentEnv->get(name->name.lexeme);
                return false; // an existing variable: compare by value as usual
            } catch (const std::runtime_error&) {
            }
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
    // Basic blocking implementation for awaiting futures/promises
    // In a real async runtime, this would suspend execution
    expr.expression->accept(*this);
    
    // Check if the result is a recognizable Future/Promise object
    // For now, we just pass through the value as a placeholder
    // A more complete implementation would check for specific "Future" objects
}

// --- Statement Visitors ---

void Interpreter::visit(VarDecl& stmt) {
    checkDebugBreak(stmt.name.file, stmt.name.line);
    //std::cerr << "[DEBUG] VarDecl: declaring variable '" << stmt.name.lexeme << "'" << std::endl;
    RuntimeValue value;

    if (stmt.initializer) {
       // std::cerr << "[DEBUG] VarDecl: evaluating initializer..." << std::endl;
        stmt.initializer->accept(*this);
        value = lastValue;
        // A sized integer type holds only values in its range (`val b: u8 = 300;` is an error)
        if (value.type == "int" || value.type == "i64") {
            static const std::unordered_map<std::string, std::pair<long long, long long>> ranges = {
                {"i8", {-128, 127}}, {"i16", {-32768, 32767}},
                {"i32", {std::numeric_limits<int>::min(), std::numeric_limits<int>::max()}},
                {"int", {std::numeric_limits<int>::min(), std::numeric_limits<int>::max()}},
                {"u8", {0, 255}}, {"u16", {0, 65535}}, {"u32", {0, 4294967295LL}},
                {"u64", {0, std::numeric_limits<long long>::max()}},
                {"usize", {0, std::numeric_limits<long long>::max()}}};
            auto range = ranges.find(stmt.typeName);
            if (range != ranges.end()) {
                long long number = wideIntOf(value);
                if (number < range->second.first || number > range->second.second) {
                    error("Value " + std::to_string(number) + " does not fit in " + stmt.typeName + " (" +
                          std::to_string(range->second.first) + ".." + std::to_string(range->second.second) +
                          "), the declared type of '" + stmt.name.lexeme + "'");
                }
            }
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

        functions[stmt.name.lexeme] = func;
    }
}

void Interpreter::visit(ClassDecl& stmt) {
    // Store class definition for later instantiation
    Class cls;
    cls.name = stmt.name.lexeme;
    cls.moduleName = currentModuleName;  // Track which module this class belongs to
    cls.methods = std::ref(stmt.methods);  // Safe reference instead of raw pointer
    if (stmt.superclass) cls.superclassName = stmt.superclass->name.lexeme;
    cls.isStruct = stmt.isStruct;
    classes[stmt.name.lexeme] = cls;
}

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
        // Store the enum value as an integer (its index)
        RuntimeValue value(std::any(static_cast<int>(i)), "int");
        currentEnv->define(fullName, value);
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
            std::string exeStdDir = (fs::path(exeBuf).parent_path().parent_path().parent_path() / "std").string();
            searchPaths.push_back(exeStdDir + "/" + searchName);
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

void Interpreter::visit(BlockStmt& stmt) {
    auto savedEnv = currentEnv;
    enterScope();
    try {
        for (const auto& s : stmt.statements) {
            if (s) s->accept(*this);
        }
    } catch (...) {
        currentEnv = savedEnv;
        throw;
    }
    currentEnv = savedEnv;
}

void Interpreter::visit(ExpressionStmt& stmt) {
    // Debug break - use expression position if available
    if (debugEngine_ && debugEngine_->isEnabled()) {
        // ExpressionStmt doesn't have its own token, but the expression might
        // We'll rely on statement-level breaks in other visitors
    }
    // Just evaluate the expression and discard the result
    stmt.expression->accept(*this);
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
        enterScope();
        currentEnv->define(stmt.variable.lexeme, element);
        try {
            stmt.body->accept(*this);
        } catch (BreakException&) {
            currentEnv = savedEnv;
            return false;
        } catch (ContinueException&) {
            currentEnv = savedEnv;
            return true;
        } catch (...) {
            currentEnv = savedEnv;
            throw;
        }
        currentEnv = savedEnv;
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
            if (!runBody(RuntimeValue(entry.first))) break;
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
    try {
        expr.expression->accept(*this);
        value = lastValue;
    } catch (ReturnException&) {
        throw;
    } catch (BreakException&) {
        throw;
    } catch (ContinueException&) {
        throw;
    } catch (std::exception&) {
        // A thrown value or runtime error while evaluating the operand counts as failure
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
                    else failed = true;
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
        if (expr.elseBlock) expr.elseBlock->accept(*this);
        lastValue = RuntimeValue();
        return;
    }
    lastValue = value;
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

void Interpreter::visit(SelectStmt& stmt) {
    // Implement Go-style select with non-blocking checks
    // Try each case in order, execute first one that's ready
    // If no case is ready, execute default (else) case if present

    bool caseExecuted = false;
    SelectCase* defaultCase = nullptr;

    // First pass: try to find a ready case
    for (auto& selectCase : stmt.cases) {
        if (selectCase.kind == SelectCase::Kind::DEFAULT) {
            defaultCase = &selectCase;
            continue;
        }

        if (selectCase.kind == SelectCase::Kind::RECEIVE) {
            // Evaluate the channel expression
            selectCase.channel->accept(*this);
            RuntimeValue channelValue = lastValue;

            if (isChannelValue(channelValue)) {
                auto channelObj = channelValue.asObject();
                if (channelObj) {
                    // Check if channel has data (non-blocking)
                    auto queueIt = channelObj->fields.find("__queue");
                    if (queueIt != channelObj->fields.end()) {
                        if (auto* queuePtr = std::get_if<std::any>(&queueIt->second.value)) {
                            try {
                                auto& queue = std::any_cast<std::vector<RuntimeValue>&>(*queuePtr);
                                if (!queue.empty()) {
                                    // Receive value
                                    RuntimeValue receivedValue = queue.front();
                                    queue.erase(queue.begin());

                                    // Store in variable if specified
                                    if (!selectCase.variable.lexeme.empty()) {
                                        currentEnv->define(selectCase.variable.lexeme, receivedValue);
                                    }

                                    // Execute case body
                                    if (selectCase.body) {
                                        selectCase.body->accept(*this);
                                    }
                                    caseExecuted = true;
                                    break;
                                }
                            } catch (...) {}
                        }
                    }
                }
            }
        }
        else if (selectCase.kind == SelectCase::Kind::SEND) {
            // Evaluate the channel expression
            selectCase.channel->accept(*this);
            RuntimeValue channelValue = lastValue;

            if (isChannelValue(channelValue)) {
                auto channelObj = channelValue.asObject();
                if (channelObj) {
                    // Evaluate the value to send
                    selectCase.sendValue->accept(*this);
                    RuntimeValue sendValue = lastValue;

                    // Add to channel queue
                    auto queueIt = channelObj->fields.find("__queue");
                    if (queueIt != channelObj->fields.end()) {
                        if (auto* queuePtr = std::get_if<std::any>(&queueIt->second.value)) {
                            try {
                                auto& queue = std::any_cast<std::vector<RuntimeValue>&>(*queuePtr);
                                queue.push_back(sendValue);
                                interpreterChanged.notify_all();

                                // Execute case body
                                if (selectCase.body) {
                                    selectCase.body->accept(*this);
                                }
                                caseExecuted = true;
                                break;
                            } catch (...) {}
                        }
                    }
                }
            }
        }
    }

    // If no case executed, run default case
    if (!caseExecuted && defaultCase != nullptr) {
        if (defaultCase->body) {
            defaultCase->body->accept(*this);
        }
    }
}

// --- Helper Methods ---

RuntimeValue Interpreter::evaluateNativeCall(const std::string& moduleName,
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
            for (const auto& stmt : *func.body->get()) {
                if (stmt) stmt->accept(*this);
            }
            result = RuntimeValue(std::any(), "void");
        } else {
            // Native function fallback
            // Try to find the function in NativeRegistry across all loaded modules
            auto& registry = NativeRegistry::getInstance();
            bool found = false;

            // Check all loaded modules (covers gui, collections, math, etc.)
            for (const auto& [modName, _] : moduleFunctions) {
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
                 result = RuntimeValue(std::any(), "void");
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
    // Save previous executing module context
    std::string previousModule = currentExecutingModule;
    currentExecutingModule = moduleName;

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
            for (const auto& stmt : *funcDecl->body) {
                if (stmt) {
                    stmt->accept(*this);
                }
            }
            result = RuntimeValue(std::any(), "void");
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

    std::vector<std::pair<std::string, RuntimeValue>> named;
    named.swap(pendingNamedArgs);

    // Create a new class instance
    auto instance = std::make_shared<ClassInstance>();
    instance->className = className;

    // Register with garbage collector for cycle detection
    gc.registerObject(instance);

    // Fields, inherited ones first: the declared initialiser, or the type's zero value
    std::vector<std::string> chain;
    for (std::string current = className; chain.size() < 64 && classes.count(current);) {
        chain.push_back(current);
        current = classes[current].superclassName;
        if (current.empty()) break;
    }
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
            closure->body->accept(*this);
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

void Interpreter::executeHttpHandler(const RuntimeValue& handler, HttpRequestInternal& req, HttpResponseInternal& res) {
    ForeignTurn turn(*this);

    // Create Request object
    auto reqObj = std::make_shared<ClassInstance>();
    reqObj->className = "Request";
    reqObj->fields["method"] = RuntimeValue(methodToString(req.method));
    reqObj->fields["url"] = RuntimeValue(req.url);
    reqObj->fields["path"] = RuntimeValue(req.path);
    reqObj->fields["query"] = RuntimeValue(req.query);
    reqObj->fields["body"] = RuntimeValue(req.body);
    reqObj->fields["remoteAddr"] = RuntimeValue(req.remoteAddr);

    // Convert headers to a map
    std::unordered_map<std::string, std::any> headerMap;
    for (const auto& [key, value] : req.headers) {
        headerMap[key] = value;
    }
    reqObj->fields["headers"] = RuntimeValue(std::any(headerMap), "map<string, string>");

    // Convert query params to a map
    std::unordered_map<std::string, std::any> queryMap;
    for (const auto& [key, value] : req.queryParams) {
        queryMap[key] = value;
    }
    reqObj->fields["queryParams"] = RuntimeValue(std::any(queryMap), "map<string, string>");

    // Convert path params to a map
    std::unordered_map<std::string, std::any> pathMap;
    for (const auto& [key, value] : req.pathParams) {
        pathMap[key] = value;
    }
    reqObj->fields["pathParams"] = RuntimeValue(std::any(pathMap), "map<string, string>");
    reqObj->fields["params"] = RuntimeValue(std::any(pathMap), "map<string, string>");

    // Create Response object
    auto resObj = std::make_shared<ClassInstance>();
    resObj->className = "Response";
    resObj->fields["statusCode"] = RuntimeValue(200);
    resObj->fields["body"] = RuntimeValue(std::string(""));
    std::unordered_map<std::string, std::any> resHeaders;
    resHeaders["Content-Type"] = std::string("text/plain");
    resObj->fields["headers"] = RuntimeValue(std::any(resHeaders), "map<string, string>");

    // Call the handler
    std::vector<RuntimeValue> args;
    args.push_back(RuntimeValue(reqObj));
    args.push_back(RuntimeValue(resObj));

    try {
        executeCallback(handler, args);
    } catch (const std::exception& e) {
        res.statusCode = 500;
        res.body = "{\"error\": \"" + std::string(e.what()) + "\"}";
        res.headers["Content-Type"] = "application/json";
        return;
    }

    // Extract response data
    if (resObj->fields.count("statusCode")) {
        auto& statusVal = resObj->fields["statusCode"];
        if (statusVal.type == "int") {
            res.statusCode = statusVal.asInt();
        }
    }

    if (resObj->fields.count("body")) {
        auto& bodyVal = resObj->fields["body"];
        if (bodyVal.type == "string") {
            res.body = bodyVal.asString();
        }
    }

    if (resObj->fields.count("headers")) {
        auto& headersVal = resObj->fields["headers"];
        if (headersVal.type.starts_with("map")) {
            try {
                auto* anyPtr = std::get_if<std::any>(&headersVal.value);
                if (anyPtr) {
                    auto headers = std::any_cast<std::unordered_map<std::string, std::any>>(*anyPtr);
                    for (const auto& [key, value] : headers) {
                        if (value.type() == typeid(std::string)) {
                            res.headers[key] = std::any_cast<std::string>(value);
                        }
                    }
                }
            } catch (...) {}
        }
    }
}

bool Interpreter::executeHttpMiddleware(const RuntimeValue& middleware, HttpRequestInternal& req, HttpResponseInternal& res) {
    ForeignTurn turn(*this);

    // Create Request object (same as handler)
    auto reqObj = std::make_shared<ClassInstance>();
    reqObj->className = "Request";
    reqObj->fields["method"] = RuntimeValue(methodToString(req.method));
    reqObj->fields["url"] = RuntimeValue(req.url);
    reqObj->fields["path"] = RuntimeValue(req.path);
    reqObj->fields["query"] = RuntimeValue(req.query);
    reqObj->fields["body"] = RuntimeValue(req.body);
    reqObj->fields["remoteAddr"] = RuntimeValue(req.remoteAddr);

    // Convert headers to a map
    std::unordered_map<std::string, std::any> headerMap;
    for (const auto& [key, value] : req.headers) {
        headerMap[key] = value;
    }
    reqObj->fields["headers"] = RuntimeValue(std::any(headerMap), "map<string, string>");

    // Convert query params to a map
    std::unordered_map<std::string, std::any> queryMap;
    for (const auto& [key, value] : req.queryParams) {
        queryMap[key] = value;
    }
    reqObj->fields["queryParams"] = RuntimeValue(std::any(queryMap), "map<string, string>");

    // Convert path params to a map
    std::unordered_map<std::string, std::any> pathMap;
    for (const auto& [key, value] : req.pathParams) {
        pathMap[key] = value;
    }
    reqObj->fields["pathParams"] = RuntimeValue(std::any(pathMap), "map<string, string>");
    reqObj->fields["params"] = RuntimeValue(std::any(pathMap), "map<string, string>");

    // Create Response object
    auto resObj = std::make_shared<ClassInstance>();
    resObj->className = "Response";
    resObj->fields["statusCode"] = RuntimeValue(res.statusCode);  // Preserve existing status
    resObj->fields["body"] = RuntimeValue(res.body);
    std::unordered_map<std::string, std::any> resHeaders;
    for (const auto& [key, value] : res.headers) {
        resHeaders[key] = value;
    }
    if (resHeaders.empty()) {
        resHeaders["Content-Type"] = std::string("text/plain");
    }
    resObj->fields["headers"] = RuntimeValue(std::any(resHeaders), "map<string, string>");

    // Create a "next called" flag
    bool nextCalled = false;

    // Create the "next" function that sets the flag
    auto nextClosure = std::make_shared<Closure>();
    nextClosure->params = {};
    nextClosure->body = nullptr;
    nextClosure->env = currentEnv;

    // We need to track whether next() was called
    // Create a special flag field on the response object
    reqObj->fields["__nextCalled"] = RuntimeValue(false);

    // Call the middleware with (req, res, next)
    // The next function is a no-op callback - middleware behavior signals continuation
    std::vector<RuntimeValue> args;
    args.push_back(RuntimeValue(reqObj));
    args.push_back(RuntimeValue(resObj));

    // Create a simple next function that sets a flag
    // For now, middleware returns to indicate continuation
    // A more sophisticated implementation would use a callback

    try {
        RuntimeValue result = executeCallback(middleware, args);

        // Check if middleware explicitly returned false to stop chain
        if (result.type == "bool" && !result.asBool()) {
            nextCalled = false;
        } else {
            // By default, continue the chain unless response was sent with error
            nextCalled = true;
        }
    } catch (const std::exception& e) {
        res.statusCode = 500;
        res.body = "{\"error\": \"Middleware error: " + std::string(e.what()) + "\"}";
        res.headers["Content-Type"] = "application/json";
        return false;
    }

    // Extract any modifications made to the response
    if (resObj->fields.count("statusCode")) {
        auto& statusVal = resObj->fields["statusCode"];
        if (statusVal.type == "int") {
            res.statusCode = statusVal.asInt();
        }
    }

    if (resObj->fields.count("body")) {
        auto& bodyVal = resObj->fields["body"];
        if (bodyVal.type == "string") {
            res.body = bodyVal.asString();
        }
    }

    if (resObj->fields.count("headers")) {
        auto& headersVal = resObj->fields["headers"];
        if (headersVal.type.starts_with("map")) {
            try {
                auto* anyPtr = std::get_if<std::any>(&headersVal.value);
                if (anyPtr) {
                    auto headers = std::any_cast<std::unordered_map<std::string, std::any>>(*anyPtr);
                    for (const auto& [key, value] : headers) {
                        if (value.type() == typeid(std::string)) {
                            res.headers[key] = std::any_cast<std::string>(value);
                        }
                    }
                }
            } catch (...) {}
        }
    }

    // Also update request modifications back (e.g., middleware might add auth info)
    if (reqObj->fields.count("headers")) {
        auto& headersVal = reqObj->fields["headers"];
        if (headersVal.type.starts_with("map")) {
            try {
                auto* anyPtr = std::get_if<std::any>(&headersVal.value);
                if (anyPtr) {
                    auto headers = std::any_cast<std::unordered_map<std::string, std::any>>(*anyPtr);
                    req.headers.clear();
                    for (const auto& [key, value] : headers) {
                        if (value.type() == typeid(std::string)) {
                            req.headers[key] = std::any_cast<std::string>(value);
                        }
                    }
                }
            } catch (...) {}
        }
    }

    return nextCalled;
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
