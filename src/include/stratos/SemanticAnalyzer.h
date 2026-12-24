#ifndef STRATOS_SEMANTIC_ANALYZER_H
#define STRATOS_SEMANTIC_ANALYZER_H

#include "AST.h"
#include "SymbolTable.h"
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <string>
#include <functional>

namespace stratos {

// Memory management configuration for semantic analysis
struct MemoryModeConfig {
    bool gcEnabled = true;        // GC is enabled by default
    bool allowManualMemory = false; // Allow manual memory management alongside GC
};

class SemanticAnalyzer : public ASTVisitor {
public:
    SemanticAnalyzer(std::string projectRoot = ".", MemoryModeConfig memConfig = {});
    
    // Returns true if no errors were found
    bool analyze(const std::vector<std::unique_ptr<Stmt>>& statements);

    // Visitor Implementation
    void visit(BinaryExpr& expr) override;
    void visit(UnaryExpr& expr) override;
    void visit(LiteralExpr& expr) override;
    void visit(VariableExpr& expr) override;
    void visit(CallExpr& expr) override;
    void visit(IndexExpr& expr) override;
    void visit(GroupingExpr& expr) override;
    void visit(CastExpr& expr) override;
    void visit(AwaitExpr& expr) override;
    void visit(MapLiteralExpr& expr) override;
    void visit(ArrayLiteralExpr& expr) override;
    void visit(LambdaExpr& expr) override;
    void visit(StructInitExpr& expr) override;
    void visit(WhenExpr& expr) override;
    void visit(InterpolatedStringExpr& expr) override;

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
    void visit(ExpectExpr& expr) override;
    void visit(IfExpr& expr) override;
    void visit(ThrowExpr& expr) override;
    void visit(ElvisExpr& expr) override;
    void visit(SafeNavExpr& expr) override;
    void visit(SteppedRangeExpr& expr) override;
    void visit(GoStmt& stmt) override;

private:
    SymbolTable symbolTable;
    bool hadError = false;
    std::vector<std::string> loadedModules; // Track already loaded modules
    std::string lastExprType; // Track the type of the last evaluated expression
    std::string currentClassName; // Track current class name for 'this' context
    bool currentFunctionIsAsync = false; // Track if we're inside an async function/lambda
    // Declared return type of the function being analyzed; empty inside lambdas and for
    // functions without a declared type (return values are not checked there).
    std::string currentFunctionReturnType;
    std::string currentFunctionName; // "" outside any function body
    // Type of an expression when it is known for certain to be int, double, float, string or
    // bool; empty otherwise (any, unknown, generics, calls, member access...).
    std::string certainType(Expr* expr);
    bool collectPatternBindings(Expr* cond, bool hasGuard, std::vector<Token>& bindings);
    int loopDepth = 0; // Track if we are inside a loop

    std::string projectRoot;
    MemoryModeConfig memoryConfig; // Memory management configuration
    std::unordered_map<std::string, std::unordered_map<std::string, Symbol>> classMembers; // Store members of classes for access control

    void error(const std::string& message); // Generic (no loc)
    void error(Token token, const std::string& message); // With loc
    void warning(Token token, const std::string& message); // Printed; does not fail the check

    // Optional values known to hold a value at this point ("u", "this.next"): narrowed by
    // `if u != None`, `if u.isSome()`, `if u == None { return; }`, `u != None && ...`
    std::unordered_set<std::string> presentOptionals;
    std::vector<std::string> assignedPaths; // Paths assigned since some branch began
    std::unordered_set<const Expr*> optionalReceivers; // `x` in x.unwrap(), x.isSome(): stays an Optional
    int quietDepth = 0;                     // > 0: a trial pass over a loop body, nothing is reported
    void noteNarrowed(Expr& expr, const std::string& path);
    void checkWrappedValue(const Token& at, const std::string& declared, Expr* value, const std::string& where);
    void visitLoop(const std::function<void()>& visitIteration);
    bool whenIsStatement = false;            // The `when` being visited is a statement
    size_t pipedArguments = 0;               // Arguments the next call receives from `|>`
    void collectPresence(Expr* condition, bool whenTrue, std::vector<std::string>& paths);
    void forgetPresence(const std::string& path);
    void visitNarrowed(const std::vector<std::string>& present, const std::function<void()>& visitBranch);
    bool isNonOptionalType(const std::string& type);
    void errorWithSuggestion(Token token, const std::string& message, const std::string& suggestion); // With suggestion (Rust-style)
    void defineNativeFunctions(); // define print, etc.

    // What the checks on classes, interfaces and struct literals need to know
    // What a call has to supply: the parameters of a function, method or constructor
    struct CallShape {
        std::vector<std::string> paramNames;
        std::vector<std::string> paramTypes;
        size_t requiredParams = 0;   // Parameters without a default value (the variadic one aside)
        bool isVariadic = false;
        bool certain = true;         // False when two declarations share the name and differ
    };
    static CallShape callShapeOf(const FunctionDecl& decl);
    void checkCall(const Token& at, const std::string& kind, const std::string& name,
                   const CallShape& shape, CallExpr& expr, size_t piped);
    const CallShape* methodCallShape(const std::string& className, const std::string& method);
    std::unordered_map<std::string, std::unordered_map<std::string, CallShape>> moduleCallShapes; // module -> function
    struct ClassShape {
        std::unordered_map<std::string, CallShape> calls; // Per method, and "constructor"
        bool isStruct = false;
        bool isInterface = false;
        bool ambiguous = false;                 // Two declarations share the name
        std::string superclass;
        std::vector<std::string> parents;       // Superclass and interfaces, as written
        std::vector<std::string> fields;        // In declaration order
        std::vector<std::string> implemented;   // Methods with a body
        std::vector<std::string> required;      // Methods without one
        // Per method: its parameter and return types ("float,int->string") and how to show it
        std::unordered_map<std::string, std::pair<std::string, std::string>> signatures;
    };
    std::unordered_map<std::string, ClassShape> classShapes;
    void noteClassShape(ClassDecl& decl);
    std::unordered_map<std::string, std::unordered_set<std::string>> declaredWithoutBody; // module -> functions
    std::unordered_map<std::string, std::unordered_set<std::string>> declaredWithBody;
    void noteModuleFunction(const std::string& modulePath, FunctionDecl& decl);
    void checkLiteralElements(const Token& name, const std::string& declared, Expr* literal, const std::string& whole);
    bool isUnimplemented(const std::string& module, const std::string& function);
    std::string missingBehind(const std::string& module, const std::string& function);
    std::unordered_map<std::string, std::unordered_set<std::string>> privateModuleFunctions; // module -> `private fn`
    std::string loadingModule;   // the std module whose bodies are being analysed, or ""
    std::unordered_map<std::string, std::unordered_set<std::string>> moduleCalls; // module.function -> bare calls
    // std/NATIVE_IN_INTERPRETER: what the interpreter implements without a body in std
    std::unordered_set<std::string> implementedInInterpreter;
    bool implementedListLoaded = false;
    void loadImplementedList(const std::string& moduleFile, const std::string& module);
    std::unordered_set<std::string> listedModules;    // modules of an std that has the list
    std::unordered_set<std::string> unjudgedModules;  // modules of an std without it
    std::unordered_map<std::string, std::string> stdClassModules; // class -> module that declares it
    bool isUnimplementedMethod(const std::string& className, const std::string& method);
    std::unordered_map<std::string, std::unordered_set<std::string>> enumVariants;
    void noteEnum(EnumDecl& decl);
    bool breaksOut(Stmt* stmt);
    bool whenIsExhaustive(WhenExpr& when);
    bool isMemberAccessible(const std::string& className, const Symbol& member);
    std::unordered_set<std::string> incompleteModules; // Not found, or did not parse
    std::unordered_set<std::string> functionBodies; // "file\nname" of functions with a body
    bool noteFunctionBody(FunctionDecl& decl);      // false if it was already defined
    bool isKnownTypeName(const std::string& typeName);
    void checkTypeName(const Token& at, const std::string& typeName);
    bool definitelyReturns(Stmt* stmt);
    bool definitelyLeaves(Stmt* stmt);
    void checkWhenCoverage(WhenExpr& when);
    void loadModule(const std::string& moduleName); // Load module definitions
    std::string inferType(Expr* expr); // Infer the type of an expression
    void checkGCSyntax(Token token, const std::string& className); // Check for GC syntax when GC is disabled
};

} // namespace stratos

#endif // STRATOS_SEMANTIC_ANALYZER_H
