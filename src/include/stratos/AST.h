#ifndef STRATOS_AST_H
#define STRATOS_AST_H

#include "Token.h"
#include "DocComment.h"
#include <memory>
#include <vector>
#include <string>

namespace stratos {

// Forward declarations
class Expr;
class Stmt;
class BinaryExpr;
class UnaryExpr;
class LiteralExpr;
class VariableExpr;
class CallExpr;
class IndexExpr;
class GroupingExpr;
class CastExpr; // Forward declaration
class AwaitExpr; // Forward declaration
class MapLiteralExpr; // Forward declaration
class ArrayLiteralExpr; // Forward declaration
class LambdaExpr; // Forward declaration
class StructInitExpr; // Forward declaration
class WhenExpr; // Forward declaration
class ExpectExpr; // Forward declaration
class IfExpr;
class ThrowExpr;
class ElvisExpr;
class SafeNavExpr;
class SteppedRangeExpr;
class GoStmt;
class InterpolatedStringExpr; // Forward declaration
class VarDecl;
class FunctionDecl;
class ClassDecl;
class EnumDecl;
class TypeAliasDecl;
class BlockStmt;
class ExpressionStmt;
class PrintStmt;
class IfStmt;
class WhileStmt;
class ForStmt;
class ReturnStmt;
class PackageDecl;
class PackageDecl;
class UseStmt;
class BreakStmt;
class ContinueStmt;
class DeferStmt;
class DestructuringDecl;
class SelectStmt;
class TryStmt;

// Visitor Interface
class ASTVisitor {
public:
    virtual void visit(BinaryExpr& expr) = 0;
    virtual void visit(UnaryExpr& expr) = 0;
    virtual void visit(LiteralExpr& expr) = 0;
    virtual void visit(VariableExpr& expr) = 0;
    virtual void visit(CallExpr& expr) = 0;
    virtual void visit(IndexExpr& expr) = 0;
    virtual void visit(GroupingExpr& expr) = 0;
    virtual void visit(CastExpr& expr) = 0; // Visit method for CastExpr
    virtual void visit(AwaitExpr& expr) = 0; // Visit method for AwaitExpr
    virtual void visit(MapLiteralExpr& expr) = 0; // Visit method for MapLiteralExpr
    virtual void visit(ArrayLiteralExpr& expr) = 0; // Visit method for ArrayLiteralExpr
    virtual void visit(LambdaExpr& expr) = 0; // Visit method for LambdaExpr
    virtual void visit(StructInitExpr& expr) = 0; // Visit method for StructInitExpr
    virtual void visit(WhenExpr& expr) = 0; // Visit method for WhenExpr
    virtual void visit(InterpolatedStringExpr& expr) = 0; // Visit method for InterpolatedStringExpr
    virtual void visit(ExpectExpr& expr) = 0; // expect <expr> else { ... }
    virtual void visit(IfExpr& expr) = 0; // if (c) a else b, c ? a : b
    virtual void visit(ThrowExpr& expr) = 0; // throw <expr>
    virtual void visit(ElvisExpr& expr) = 0; // a ?: b
    virtual void visit(SafeNavExpr& expr) = 0; // a?.b
    virtual void visit(SteppedRangeExpr& expr) = 0; // a..b step n, a downTo b
    virtual void visit(GoStmt& stmt) = 0; // go f(x);

    virtual void visit(VarDecl& stmt) = 0;
    virtual void visit(FunctionDecl& stmt) = 0;
    virtual void visit(ClassDecl& stmt) = 0;
    virtual void visit(EnumDecl& stmt) = 0;
    virtual void visit(TypeAliasDecl& stmt) = 0;
    virtual void visit(PackageDecl& stmt) = 0;
    virtual void visit(UseStmt& stmt) = 0;
    virtual void visit(BlockStmt& stmt) = 0;
    virtual void visit(ExpressionStmt& stmt) = 0;
    virtual void visit(PrintStmt& stmt) = 0;
    virtual void visit(IfStmt& stmt) = 0;
    virtual void visit(WhileStmt& stmt) = 0;
    virtual void visit(ForStmt& stmt) = 0;
    virtual void visit(ReturnStmt& stmt) = 0;
    virtual void visit(BreakStmt& stmt) = 0;
    virtual void visit(ContinueStmt& stmt) = 0;
    virtual void visit(DeferStmt& stmt) = 0;
    virtual void visit(DestructuringDecl& stmt) = 0;
    virtual void visit(SelectStmt& stmt) = 0;
    virtual void visit(TryStmt& stmt) = 0;
};

// Base Node
class ASTNode {
public:
    virtual ~ASTNode() = default;
    virtual void accept(ASTVisitor& visitor) = 0;
};

// --- Expressions ---

class Expr : public ASTNode {
public:
    // Set by the semantic analysis on a variable or `a.b` path of Optional type where a
    // test has shown it to hold a value (`if x != None { ... x ... }`): there the
    // expression stands for the value inside, and the interpreter takes it out.
    bool narrowed = false;
};

class BinaryExpr : public Expr {
public:
    std::unique_ptr<Expr> left;
    Token op;
    std::unique_ptr<Expr> right;

    BinaryExpr(std::unique_ptr<Expr> left, Token op, std::unique_ptr<Expr> right)
        : left(std::move(left)), op(op), right(std::move(right)) {}

    void accept(ASTVisitor& visitor) override { visitor.visit(*this); }
};

class UnaryExpr : public Expr {
public:
    Token op;
    std::unique_ptr<Expr> right;

    UnaryExpr(Token op, std::unique_ptr<Expr> right)
        : op(op), right(std::move(right)) {}

    void accept(ASTVisitor& visitor) override { visitor.visit(*this); }
};

class LiteralExpr : public Expr {
public:
    std::string value; 
    TokenType type;
    // The number a NUMBER literal stands for, kept by the interpreter after it has read
    // the text once (0 = not read yet, 1 = an int, 2 = a double; larger integers are not kept)
    int numberKind = 0;
    int intNumber = 0;
    double doubleNumber = 0.0;

    LiteralExpr(std::string value, TokenType type) : value(value), type(type) {}

    void accept(ASTVisitor& visitor) override { visitor.visit(*this); }
};

class VariableExpr : public Expr {
public:
    Token name;

    VariableExpr(Token name) : name(name) {}

    void accept(ASTVisitor& visitor) override { visitor.visit(*this); }
};

class CallExpr : public Expr {
public:
    std::unique_ptr<Expr> callee;
    Token paren;
    std::vector<std::unique_ptr<Expr>> arguments;
    // Parallel to `arguments` when the call has named arguments (`f(a: 1)`): the name, or
    // "" for a positional argument. Empty when no argument is named.
    std::vector<std::string> argNames;

    CallExpr(std::unique_ptr<Expr> callee, Token paren, std::vector<std::unique_ptr<Expr>> arguments)
        : callee(std::move(callee)), paren(paren), arguments(std::move(arguments)) {}

    void accept(ASTVisitor& visitor) override { visitor.visit(*this); }
};

class IndexExpr : public Expr {
public:
    std::unique_ptr<Expr> object;
    std::unique_ptr<Expr> index;
    Token bracket;

    IndexExpr(std::unique_ptr<Expr> object, std::unique_ptr<Expr> index, Token bracket)
        : object(std::move(object)), index(std::move(index)), bracket(bracket) {}

    void accept(ASTVisitor& visitor) override { visitor.visit(*this); }
};

class GroupingExpr : public Expr {
public:
    std::unique_ptr<Expr> expression;

    GroupingExpr(std::unique_ptr<Expr> expression)
        : expression(std::move(expression)) {}

    void accept(ASTVisitor& visitor) override { visitor.visit(*this); }
};

class CastExpr : public Expr {
public:
    std::unique_ptr<Expr> expression;
    Token typeToken; // The token representing the target type (e.g., INT, DOUBLE)
    bool isSafe;

    CastExpr(std::unique_ptr<Expr> expression, Token typeToken, bool isSafe = false)
        : expression(std::move(expression)), typeToken(typeToken), isSafe(isSafe) {}

    void accept(ASTVisitor& visitor) override { visitor.visit(*this); }
};

class AwaitExpr : public Expr {
public:
    Token keyword;
    std::unique_ptr<Expr> expression;

    AwaitExpr(Token keyword, std::unique_ptr<Expr> expression)
        : keyword(keyword), expression(std::move(expression)) {}

    void accept(ASTVisitor& visitor) override { visitor.visit(*this); }
};

class MapLiteralExpr : public Expr {
public:
    std::vector<std::pair<std::string, std::unique_ptr<Expr>>> entries;
    bool intKeys = false; // Every key was written as an integer: {1: "one"}

    MapLiteralExpr(std::vector<std::pair<std::string, std::unique_ptr<Expr>>> entries)
        : entries(std::move(entries)) {}

    void accept(ASTVisitor& visitor) override { visitor.visit(*this); }
};

class ArrayLiteralExpr : public Expr {
public:
    std::vector<std::unique_ptr<Expr>> elements;

    ArrayLiteralExpr(std::vector<std::unique_ptr<Expr>> elements)
        : elements(std::move(elements)) {}

    void accept(ASTVisitor& visitor) override { visitor.visit(*this); }
};

class LambdaExpr : public Expr {
public:
    std::vector<Token> params;
    std::unique_ptr<Stmt> body; // Usually BlockStmt
    bool isAsync = false;
    bool spawnsCall = false;    // Wraps the call of `go f(x);` (set by the parser)

    LambdaExpr(std::vector<Token> params, std::unique_ptr<Stmt> body, bool isAsync = false)
        : params(std::move(params)), body(std::move(body)), isAsync(isAsync) {}

    void accept(ASTVisitor& visitor) override { visitor.visit(*this); }
};

class StructInitExpr : public Expr {
public:
    Token name;
    std::vector<std::pair<std::string, std::unique_ptr<Expr>>> fields;

    StructInitExpr(Token name, std::vector<std::pair<std::string, std::unique_ptr<Expr>>> fields)
        : name(name), fields(std::move(fields)) {}

    void accept(ASTVisitor& visitor) override { visitor.visit(*this); }
};

struct WhenCase {
    std::vector<std::unique_ptr<Expr>> conditions; // Empty for 'else'
    std::unique_ptr<Stmt> body; // Can be BlockStmt or single statement
    bool isElse = false;
    std::unique_ptr<Expr> guard; // Optional: `pattern if condition -> ...`

    WhenCase(std::vector<std::unique_ptr<Expr>> conditions, std::unique_ptr<Stmt> body, bool isElse = false)
        : conditions(std::move(conditions)), body(std::move(body)), isElse(isElse) {}
};

class WhenExpr : public Expr {
public:
    std::unique_ptr<Expr> condition; // Optional, for 'when (x) { ... }' vs 'when { ... }'
    std::vector<WhenCase> cases;
    Token keyword; // `when`, for messages (not set for a `when` the parser makes up)

    WhenExpr(std::unique_ptr<Expr> condition, std::vector<WhenCase> cases)
        : condition(std::move(condition)), cases(std::move(cases)) {}

    void accept(ASTVisitor& visitor) override { visitor.visit(*this); }
};

// expect <expr> else { ... }
// Evaluates <expr>. If it is a failed Result (isOk == false) or None/void, the else
// block runs (it normally diverges with return/break/continue). Otherwise the
// expression yields the unwrapped success value.
class ExpectExpr : public Expr {
public:
    Token keyword;
    std::unique_ptr<Expr> expression;
    std::unique_ptr<Stmt> elseBlock;
    Token errorName; // `else (e) { ... }`: the failure, named in the block (empty lexeme without it)

    ExpectExpr(Token keyword, std::unique_ptr<Expr> expression, std::unique_ptr<Stmt> elseBlock)
        : keyword(keyword), expression(std::move(expression)), elseBlock(std::move(elseBlock)) {}

    void accept(ASTVisitor& visitor) override { visitor.visit(*this); }
};

// `if (c) a else b` and `c ? a : b` as a value: only the selected branch is evaluated
class IfExpr : public Expr {
public:
    Token keyword;
    std::unique_ptr<Expr> condition;
    std::unique_ptr<Expr> thenBranch;
    std::unique_ptr<Expr> elseBranch;

    IfExpr(Token keyword, std::unique_ptr<Expr> condition, std::unique_ptr<Expr> thenBranch,
           std::unique_ptr<Expr> elseBranch)
        : keyword(keyword), condition(std::move(condition)), thenBranch(std::move(thenBranch)),
          elseBranch(std::move(elseBranch)) {}

    void accept(ASTVisitor& visitor) override { visitor.visit(*this); }
};

// `throw <expr>`: a statement (`throw e;`) and the right side of `a ?: throw e`
class ThrowExpr : public Expr {
public:
    Token keyword;
    std::unique_ptr<Expr> value;

    ThrowExpr(Token keyword, std::unique_ptr<Expr> value) : keyword(keyword), value(std::move(value)) {}

    void accept(ASTVisitor& visitor) override { visitor.visit(*this); }
};

// `a ?: b`: a, unwrapped, when it has a value; otherwise b (evaluated only then)
class ElvisExpr : public Expr {
public:
    Token op;
    std::unique_ptr<Expr> left;
    std::unique_ptr<Expr> right;

    ElvisExpr(Token op, std::unique_ptr<Expr> left, std::unique_ptr<Expr> right)
        : op(op), left(std::move(left)), right(std::move(right)) {}

    void accept(ASTVisitor& visitor) override { visitor.visit(*this); }
};

// `a?.b` and `a?.m(x)`: None when a has no value, otherwise the member of the value.
// `access` is the function `(it) => it.b` applied to the value.
class SafeNavExpr : public Expr {
public:
    Token op;
    std::unique_ptr<Expr> subject;
    std::unique_ptr<Expr> access;

    SafeNavExpr(Token op, std::unique_ptr<Expr> subject, std::unique_ptr<Expr> access)
        : op(op), subject(std::move(subject)), access(std::move(access)) {}

    void accept(ASTVisitor& visitor) override { visitor.visit(*this); }
};

// `a..b step n`, `a..=b step n`, `a downTo b [step n]` (a plain a..b is a BinaryExpr)
class SteppedRangeExpr : public Expr {
public:
    Token op;
    std::unique_ptr<Expr> from;
    std::unique_ptr<Expr> to;
    std::unique_ptr<Expr> step;
    bool inclusive;
    bool descending;

    SteppedRangeExpr(Token op, std::unique_ptr<Expr> from, std::unique_ptr<Expr> to, std::unique_ptr<Expr> step,
                     bool inclusive, bool descending)
        : op(op), from(std::move(from)), to(std::move(to)), step(std::move(step)), inclusive(inclusive),
          descending(descending) {}

    void accept(ASTVisitor& visitor) override { visitor.visit(*this); }
};

// Interpolated string part - either a literal string or an expression
struct InterpolatedPart {
    bool isExpression;
    std::string literal; // For string literals
    std::unique_ptr<Expr> expression; // For interpolated expressions

    InterpolatedPart(const std::string& lit) : isExpression(false), literal(lit), expression(nullptr) {}
    InterpolatedPart(std::unique_ptr<Expr> expr) : isExpression(true), expression(std::move(expr)) {}

    // Move constructor
    InterpolatedPart(InterpolatedPart&&) = default;
    InterpolatedPart& operator=(InterpolatedPart&&) = default;
};

class InterpolatedStringExpr : public Expr {
public:
    std::vector<InterpolatedPart> parts;

    InterpolatedStringExpr(std::vector<InterpolatedPart> parts)
        : parts(std::move(parts)) {}

    void accept(ASTVisitor& visitor) override { visitor.visit(*this); }
};

// --- Statements ---

class Stmt : public ASTNode {};

class VarDecl : public Stmt {
public:
    Token name;
    std::string typeName;
    std::unique_ptr<Expr> initializer;
    bool isMutable;
    bool isPublic;
    std::unique_ptr<DocComment> documentation;

    VarDecl(Token name, std::string typeName, std::unique_ptr<Expr> initializer, bool isMutable, bool isPublic = false)
        : name(name), typeName(typeName), initializer(std::move(initializer)), isMutable(isMutable), isPublic(isPublic), documentation(nullptr) {}

    void accept(ASTVisitor& visitor) override { visitor.visit(*this); }
};

struct Parameter {
    Token name;
    std::string type;
    std::unique_ptr<Expr> defaultValue;
    bool isVariadic;

    // Move constructor for Parameter
    Parameter(Token name, std::string type, std::unique_ptr<Expr> defaultValue = nullptr, bool isVariadic = false)
        : name(name), type(type), defaultValue(std::move(defaultValue)), isVariadic(isVariadic) {}
        
    // Default move operations
    Parameter(Parameter&&) = default;
    Parameter& operator=(Parameter&&) = default;
};

class FunctionDecl : public Stmt {
public:
    Token name;
    std::vector<Parameter> parameters;
    std::string returnType;
    std::unique_ptr<std::vector<std::unique_ptr<Stmt>>> body; // Can be null for interfaces
    std::unique_ptr<DocComment> documentation;
    bool isPublic;
    bool isAsync;
    bool isExpressionBody = false; // true for `fn f() T => expr;` (body is a single return)
    bool isOverride = false;       // declared with `override`: a parent must have the method

    FunctionDecl(Token name, std::vector<Parameter> parameters, std::string returnType, std::unique_ptr<std::vector<std::unique_ptr<Stmt>>> body, bool isPublic = false, bool isAsync = false)
        : name(name), parameters(std::move(parameters)), returnType(returnType), body(std::move(body)), documentation(nullptr), isPublic(isPublic), isAsync(isAsync) {}

    void accept(ASTVisitor& visitor) override { visitor.visit(*this); }
};

class ClassDecl : public Stmt {
public:
    Token name;
    std::unique_ptr<VariableExpr> superclass; // Optional
    std::vector<std::unique_ptr<Stmt>> methods; // Mix of VarDecl and FunctionDecl
    std::unique_ptr<DocComment> documentation;
    bool isStruct = false;    // declared with `struct`
    bool isInterface = false; // declared with `interface`
    std::vector<Token> interfaces; // Further parents in `class C : Base, P, Q` (after `superclass`)

    ClassDecl(Token name, std::unique_ptr<VariableExpr> superclass, std::vector<std::unique_ptr<Stmt>> methods)
        : name(name), superclass(std::move(superclass)), methods(std::move(methods)), documentation(nullptr) {}

    void accept(ASTVisitor& visitor) override { visitor.visit(*this); }
};

class EnumDecl : public Stmt {
public:
    Token name;
    std::vector<Token> values; // Enum member names (e.g., RED, GREEN, BLUE)
    // Payload fields per variant, parallel to `values`. Empty for plain variants,
    // non-empty for variants declared as `Custom(r: int, g: int, b: int)`.
    std::vector<std::vector<Parameter>> payloads;
    std::unique_ptr<DocComment> documentation;

    EnumDecl(Token name, std::vector<Token> values)
        : name(name), values(std::move(values)), documentation(nullptr) {
        payloads.resize(this->values.size());
    }

    EnumDecl(Token name, std::vector<Token> values, std::vector<std::vector<Parameter>> payloads)
        : name(name), values(std::move(values)), payloads(std::move(payloads)), documentation(nullptr) {
        this->payloads.resize(this->values.size());
    }

    bool hasPayload(size_t i) const { return i < payloads.size() && !payloads[i].empty(); }

    void accept(ASTVisitor& visitor) override { visitor.visit(*this); }
};

// Type alias declaration: type Handler = Function<Request, Response, void>;
class TypeAliasDecl : public Stmt {
public:
    Token name;           // The alias name (e.g., Handler)
    std::string aliasedType;  // The type being aliased (e.g., "Function<Request, Response, void>")
    std::unique_ptr<DocComment> documentation;

    TypeAliasDecl(Token name, std::string aliasedType)
        : name(name), aliasedType(std::move(aliasedType)), documentation(nullptr) {}

    void accept(ASTVisitor& visitor) override { visitor.visit(*this); }
};

class PackageDecl : public Stmt {
public:
    Token name;
    std::vector<std::unique_ptr<Stmt>> declarations;
    std::unique_ptr<DocComment> documentation;

    PackageDecl(Token name, std::vector<std::unique_ptr<Stmt>> declarations)
        : name(name), declarations(std::move(declarations)), documentation(nullptr) {}

    void accept(ASTVisitor& visitor) override { visitor.visit(*this); }
};

class UseStmt : public Stmt {
public:
    // The module being imported: "math", or a slash-separated path for `use net.http;` ("net/http")
    Token moduleName;
    std::vector<Token> symbols; // `use math.{sqrt, PI};`: the names usable without the prefix

    UseStmt(Token moduleName)
        : moduleName(moduleName) {}

    void accept(ASTVisitor& visitor) override { visitor.visit(*this); }
};

class BlockStmt : public Stmt {
public:
    std::vector<std::unique_ptr<Stmt>> statements;

    BlockStmt(std::vector<std::unique_ptr<Stmt>> statements)
        : statements(std::move(statements)) {}

    void accept(ASTVisitor& visitor) override { visitor.visit(*this); }
};

class ExpressionStmt : public Stmt {
public:
    std::unique_ptr<Expr> expression;

    ExpressionStmt(std::unique_ptr<Expr> expression)
        : expression(std::move(expression)) {}

    void accept(ASTVisitor& visitor) override { visitor.visit(*this); }
};

class PrintStmt : public Stmt {
public:
    std::unique_ptr<Expr> expression;

    PrintStmt(std::unique_ptr<Expr> expression)
        : expression(std::move(expression)) {}

    void accept(ASTVisitor& visitor) override { visitor.visit(*this); }
};

class IfStmt : public Stmt {
public:
    std::unique_ptr<Expr> condition;
    std::unique_ptr<Stmt> thenBranch;
    std::unique_ptr<Stmt> elseBranch;

    IfStmt(std::unique_ptr<Expr> condition, std::unique_ptr<Stmt> thenBranch, std::unique_ptr<Stmt> elseBranch)
        : condition(std::move(condition)), thenBranch(std::move(thenBranch)), elseBranch(std::move(elseBranch)) {}

    void accept(ASTVisitor& visitor) override { visitor.visit(*this); }
};

class WhileStmt : public Stmt {
public:
    std::unique_ptr<Expr> condition;
    std::unique_ptr<Stmt> body;
    bool isLoop = false; // true when written as `loop { ... }` (condition is the literal `true`)

    WhileStmt(std::unique_ptr<Expr> condition, std::unique_ptr<Stmt> body, bool isLoop = false)
        : condition(std::move(condition)), body(std::move(body)), isLoop(isLoop) {}

    void accept(ASTVisitor& visitor) override { visitor.visit(*this); }
};

class ForStmt : public Stmt {
public:
    Token variable;         // Loop variable name (e.g., 'file')
    bool isMutable;         // true if 'var', false if 'val'
    std::string varType;    // Type annotation if provided
    std::unique_ptr<Expr> iterable;  // Expression to iterate over
    std::unique_ptr<Stmt> body;      // Loop body

    ForStmt(Token variable, bool isMutable, std::string varType,
            std::unique_ptr<Expr> iterable, std::unique_ptr<Stmt> body)
        : variable(variable), isMutable(isMutable), varType(varType),
          iterable(std::move(iterable)), body(std::move(body)) {}

    void accept(ASTVisitor& visitor) override { visitor.visit(*this); }
};

class ReturnStmt : public Stmt {
public:
    Token keyword;
    std::unique_ptr<Expr> value;

    ReturnStmt(Token keyword, std::unique_ptr<Expr> value)
        : keyword(keyword), value(std::move(value)) {}

    void accept(ASTVisitor& visitor) override { visitor.visit(*this); }
};

class BreakStmt : public Stmt {
public:
    Token keyword;

    BreakStmt(Token keyword) : keyword(keyword) {}

    void accept(ASTVisitor& visitor) override { visitor.visit(*this); }
};

class ContinueStmt : public Stmt {
public:
    Token keyword;

    ContinueStmt(Token keyword) : keyword(keyword) {}

    void accept(ASTVisitor& visitor) override { visitor.visit(*this); }
};

class DeferStmt : public Stmt {
public:
    Token keyword;
    std::unique_ptr<Stmt> statement; // The statement to defer (usually a call expression)

    DeferStmt(Token keyword, std::unique_ptr<Stmt> statement)
        : keyword(keyword), statement(std::move(statement)) {}

    void accept(ASTVisitor& visitor) override { visitor.visit(*this); }
};

// `go f(x);` and `go fn() { ... };`: `target` is a function value. For a call, the parser
// wraps it in a function with no parameters (LambdaExpr::spawnsCall).
class GoStmt : public Stmt {
public:
    Token keyword;
    std::unique_ptr<Expr> target;

    GoStmt(Token keyword, std::unique_ptr<Expr> target) : keyword(keyword), target(std::move(target)) {}

    void accept(ASTVisitor& visitor) override { visitor.visit(*this); }
};

// Destructuring declaration: val (a, b, c) = expr
class DestructuringDecl : public Stmt {
public:
    bool isMutable;                  // var vs val
    std::vector<Token> names;        // The variable names to bind
    std::unique_ptr<Expr> initializer; // The expression to destructure
    bool isPublic;
    bool isObject = false;           // true for `val {name, age} = obj` (bind fields by name)

    DestructuringDecl(bool isMutable, std::vector<Token> names,
                      std::unique_ptr<Expr> initializer, bool isPublic = false)
        : isMutable(isMutable), names(std::move(names)),
          initializer(std::move(initializer)), isPublic(isPublic) {}

    void accept(ASTVisitor& visitor) override { visitor.visit(*this); }
};

// Select case for channel operations
struct SelectCase {
    enum class Kind { RECEIVE, SEND, DEFAULT };
    Kind kind;
    Token variable;                  // For receive: the variable to store received value
    std::unique_ptr<Expr> channel;   // The channel expression
    std::unique_ptr<Expr> sendValue; // For send: the value to send
    std::unique_ptr<Stmt> body;      // The case body

    SelectCase(Kind kind, Token variable, std::unique_ptr<Expr> channel,
               std::unique_ptr<Expr> sendValue, std::unique_ptr<Stmt> body)
        : kind(kind), variable(variable), channel(std::move(channel)),
          sendValue(std::move(sendValue)), body(std::move(body)) {}
};

// Select statement for channel multiplexing (Go-style)
class SelectStmt : public Stmt {
public:
    Token keyword;
    std::vector<SelectCase> cases;

    SelectStmt(Token keyword, std::vector<SelectCase> cases)
        : keyword(keyword), cases(std::move(cases)) {}

    void accept(ASTVisitor& visitor) override { visitor.visit(*this); }
};

// One `catch (e: Type) { ... }` clause of a try statement
struct CatchClause {
    Token variable;              // Empty lexeme when the clause binds nothing
    std::string type;            // Declared type of the caught value ("" if omitted)
    std::unique_ptr<Stmt> block;
};

// try { ... } catch (e: E1) { ... } catch (e: E2) { ... } [finally { ... }]
class TryStmt : public Stmt {
public:
    Token keyword;
    std::unique_ptr<Stmt> tryBlock;
    std::vector<CatchClause> catches;   // Tried in order; empty for try/finally
    std::unique_ptr<Stmt> finallyBlock; // May be null

    TryStmt(Token keyword, std::unique_ptr<Stmt> tryBlock)
        : keyword(keyword), tryBlock(std::move(tryBlock)) {}

    void accept(ASTVisitor& visitor) override { visitor.visit(*this); }
};

} // namespace stratos

#endif // STRATOS_AST_H