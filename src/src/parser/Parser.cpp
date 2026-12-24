#include "stratos/Parser.h"
#include "stratos/Lexer.h"
#include <iostream>
#include <sstream>
#include <cctype>

namespace stratos {

// Doc comments (`/** ... */` and runs of `///` lines) may stand anywhere a comment may.
// They are taken out of the token stream and remembered by the token they precede, so a
// declaration can pick its own up and everything else never sees them.
Parser::Parser(const std::vector<Token>& allTokens) {
    tokens.reserve(allTokens.size());
    for (const Token& token : allTokens) {
        if (token.type == TokenType::DOC_COMMENT) {
            docComments[static_cast<int>(tokens.size())] = token;
        } else {
            tokens.push_back(token);
        }
    }
}

std::vector<std::unique_ptr<Stmt>> Parser::parse() {
    std::vector<std::unique_ptr<Stmt>> statements;
    while (!isAtEnd()) {
        try {
            auto stmt = declaration();
            statements.push_back(std::move(stmt));
        } catch (ParseError& error) {
            reportError(error);
            synchronize();
        }
    }
    return statements;
}

std::unique_ptr<Expr> Parser::parseExpression() {
    return expression();
}

void Parser::reportError(const ParseError& error) {
    errorFlag = true;
    std::string file;
    if (!tokens.empty()) {
        size_t idx = static_cast<size_t>(current) < tokens.size() ? static_cast<size_t>(current) : tokens.size() - 1;
        file = tokens[idx].file;
    }
    // Match the semantic analyzer's format: show only the file name
    size_t slash = file.find_last_of("/\\");
    if (slash != std::string::npos) file = file.substr(slash + 1);
    if (!file.empty()) file += ":";
    std::cerr << "[Error] " << file << error.line << ":" << error.column << ": " << error.what() << std::endl;
}

// True if the next token is an identifier with the given spelling. Used for
// contextual keywords (loop, go, try, catch, throw, expect, in, is)
// which stay usable as ordinary identifiers elsewhere (e.g. concurrent.go(...)).
bool Parser::checkWord(const std::string& word) {
    return check(TokenType::IDENTIFIER) && peek().lexeme == word;
}

TokenType Parser::peekTypeAt(int offset) {
    size_t idx = static_cast<size_t>(current + offset);
    if (idx >= tokens.size()) return TokenType::END_OF_FILE;
    return tokens[idx].type;
}

bool Parser::isTypeStart() {
    switch (peek().type) {
        case TokenType::IDENTIFIER: case TokenType::INT: case TokenType::DOUBLE:
        case TokenType::STRING: case TokenType::BOOL: case TokenType::VOID:
        case TokenType::ASYNC: case TokenType::OPTIONAL: case TokenType::UNIT:
        case TokenType::I8: case TokenType::I16: case TokenType::I32: case TokenType::I64:
        case TokenType::U8: case TokenType::U16: case TokenType::U32: case TokenType::U64:
        case TokenType::F32: case TokenType::F64: case TokenType::USIZE: case TokenType::ISIZE:
            return true;
        case TokenType::FN:
            // A function type: `fn counter() fn() int { ... }`
            return peekTypeAt(1) == TokenType::LEFT_PAREN;
        default:
            return false;
    }
}

// Accept an identifier, or a keyword used as a member/method name (obj.type, client.select(...)).
Token Parser::consumeMemberName(const std::string& message) {
    if (check(TokenType::IDENTIFIER)) return advance();
    switch (peek().type) {
        case TokenType::USE: case TokenType::FOR: case TokenType::IF: case TokenType::WHILE:
        case TokenType::RETURN: case TokenType::VAR: case TokenType::VAL: case TokenType::TRUE:
        case TokenType::FALSE: case TokenType::SELECT: case TokenType::TYPE: case TokenType::WHEN:
        case TokenType::CASE: case TokenType::DEFER: case TokenType::AS: case TokenType::ASYNC:
        case TokenType::AWAIT: case TokenType::PACKAGE: case TokenType::ENUM: case TokenType::STRUCT:
        case TokenType::CLASS: case TokenType::INTERFACE: case TokenType::BREAK: case TokenType::CONTINUE:
        case TokenType::NOT: case TokenType::AND: case TokenType::OR: case TokenType::INT:
        case TokenType::DOUBLE: case TokenType::BOOL: case TokenType::VOID: case TokenType::UNIT: {
            // Only word-like tokens: `&&`/`||`/`!` are spelled with symbols and are not names
            Token t = peek();
            if (t.lexeme.empty() || !(std::isalpha(static_cast<unsigned char>(t.lexeme[0])) || t.lexeme[0] == '_')) break;
            advance();
            t.type = TokenType::IDENTIFIER;
            return t;
        }
        default:
            break;
    }
    Token t = peek();
    throw ParseError(message + " Found: " + t.lexeme, t.line, t.column);
}

// --- Declarations ---

// Skips the type parameters of a generic declaration (`<T, E>`). Values are checked at
// run time, so the parameters only need to be accepted.
void Parser::skipTypeParameters() {
    if (!match({TokenType::LESS})) return;
    int depth = 1;
    while (depth > 0 && !isAtEnd()) {
        if (match({TokenType::LESS})) {
            depth++;
        } else if (match({TokenType::GREATER})) {
            depth--;
        } else if (match({TokenType::RIGHT_SHIFT})) {
            depth -= 2; // `>>` closes two generic levels
        } else {
            advance();
        }
    }
}

std::unique_ptr<Stmt> Parser::declaration() {
    try {
        // Check for doc comment before declaration
        consumeDocComment();

        // std::cout << "[Parser::declaration] Current token: " << peek().lexeme << " (type " << static_cast<int>(peek().type) << ")" << std::endl;

        // Check for common mistake: using 'function' instead of 'fn'
        if (check(TokenType::IDENTIFIER) && peek().lexeme == "function") {
            if (current + 1 < tokens.size() && tokens[current + 1].type == TokenType::IDENTIFIER) {
                throw ParseError("Stratos uses 'fn' to declare functions, not 'function'.", peek().line, peek().column);
            }
        }

        bool isPublic = match({TokenType::PUB});

        // `private` states the default (not `pub`) explicitly; on a top-level function,
        // which other packages may call by default, it keeps the function to its package
        bool isPrivate = false;
        if (!isPublic && checkWord("private") &&
            (peekTypeAt(1) == TokenType::FN || peekTypeAt(1) == TokenType::VAR || peekTypeAt(1) == TokenType::VAL ||
             peekTypeAt(1) == TokenType::CLASS || peekTypeAt(1) == TokenType::STRUCT ||
             peekTypeAt(1) == TokenType::ENUM || peekTypeAt(1) == TokenType::ASYNC)) {
            advance();
            isPrivate = true;
        }

        if (match({TokenType::VAR, TokenType::VAL})) {
            // std::cout << "[Parser::declaration] Matched VAR/VAL, calling varDeclaration()" << std::endl;
            return varDeclaration(isPublic);
        }
        // `async fn ...` declares a function; `async.delay(10);` is a call into the module
        if (check(TokenType::ASYNC) && peekTypeAt(1) != TokenType::DOT) {
            advance();
            consume(TokenType::FN, "Expect 'fn' after 'async'.");
            return fnDeclaration("function", !isPrivate, true);
        }
        // `fn name(...)` declares a function; `fn(...) { ... }` is a function value
        if (check(TokenType::FN) && peekTypeAt(1) != TokenType::LEFT_PAREN) {
            advance();
            return fnDeclaration("function", !isPrivate); // Top level functions are public by default (exported)
        }
        if (match({TokenType::CLASS, TokenType::INTERFACE})) return classDeclaration();
        if (match({TokenType::STRUCT})) return structDeclaration();
        if (match({TokenType::ENUM})) return enumDeclaration();
        if (match({TokenType::TYPE})) return typeAliasDeclaration();
        if (match({TokenType::PACKAGE})) return packageDeclaration();
        if (match({TokenType::USE})) return useStatement();
        // Clear pending doc comment if not used
        pendingDocComment.reset();

        return statement();
    } catch (ParseError& error) {
        // Report the error and resynchronise so later errors are reported too.
        // The statement is dropped; callers must check hadError() before using the AST.
        reportError(error);
        synchronize();
        return nullptr;
    }
}

std::unique_ptr<Stmt> Parser::varDeclaration(bool isPublic) {
    // Taken now: what is parsed inside the declaration has doc comments of its own
    std::unique_ptr<DocComment> ownDoc = takePendingDoc();
    bool isMutable = (previous().type == TokenType::VAR);

    // Check for destructuring declaration: val (a, b, c) = expr
    if (match({TokenType::LEFT_PAREN})) {
        std::vector<Token> names;

        // Parse the list of names
        do {
            Token varName = consume(TokenType::IDENTIFIER, "Expect variable name in destructuring.");
            names.push_back(varName);
        } while (match({TokenType::COMMA}));

        consume(TokenType::RIGHT_PAREN, "Expect ')' after destructuring names.");
        consume(TokenType::EQUAL, "Expect '=' after destructuring declaration.");

        std::unique_ptr<Expr> initializer = expression();
        consume(TokenType::SEMICOLON, "Expect ';' after destructuring declaration.");

        return std::make_unique<DestructuringDecl>(isMutable, std::move(names), std::move(initializer), isPublic);
    }

    // Object destructuring declaration: val {name, age} = expr
    if (match({TokenType::LEFT_BRACE})) {
        std::vector<Token> names;
        do {
            Token fieldName = consume(TokenType::IDENTIFIER, "Expect field name in destructuring.");
            names.push_back(fieldName);
        } while (match({TokenType::COMMA}));

        consume(TokenType::RIGHT_BRACE, "Expect '}' after destructuring names.");
        consume(TokenType::EQUAL, "Expect '=' after destructuring declaration.");

        std::unique_ptr<Expr> initializer = expression();
        consume(TokenType::SEMICOLON, "Expect ';' after destructuring declaration.");

        auto decl = std::make_unique<DestructuringDecl>(isMutable, std::move(names), std::move(initializer), isPublic);
        decl->isObject = true;
        return decl;
    }

    // Regular variable declaration (a few keywords are accepted as names, e.g. a field called `type`)
    Token name;
    if (check(TokenType::TYPE) || check(TokenType::SELECT)) {
        name = advance();
        name.type = TokenType::IDENTIFIER;
    } else {
        name = consume(TokenType::IDENTIFIER, "Expect variable name.");
    }

    std::string typeName = "";
    if (match({TokenType::COLON})) {
        typeName = parseType();
    }

    std::unique_ptr<Expr> initializer = nullptr;
    if (match({TokenType::EQUAL})) {
        initializer = expression();
    }

    consume(TokenType::SEMICOLON, "Expect ';' after variable declaration.");
    auto var = std::make_unique<VarDecl>(name, typeName, std::move(initializer), isMutable, isPublic);
    var->documentation = std::move(ownDoc);
    return var;
}

std::unique_ptr<Stmt> Parser::fnDeclaration(const std::string& kind, bool isPublic, bool isAsync) {
    // Taken now: what is parsed inside the declaration has doc comments of its own
    std::unique_ptr<DocComment> ownDoc = takePendingDoc();
    // For methods, allow keywords like 'get', 'set', 'use', 'delete' as method names
    Token name;
    if (kind == "method") {
        // Accept either an identifier or certain keywords as method names
        name = consumeMemberName("Expect method name.");
    } else if (check(TokenType::SELECT) && peekTypeAt(1) == TokenType::LEFT_PAREN) {
        // std/concurrent declares `fn select(cases: Array<SelectCase>) int;`
        name = advance();
        name.type = TokenType::IDENTIFIER;
    } else {
        name = consume(TokenType::IDENTIFIER, "Expect " + kind + " name.");
    }

    skipTypeParameters();

    consume(TokenType::LEFT_PAREN, "Expect '(' after " + kind + " name.");

    std::vector<Parameter> parameters;

    if (!check(TokenType::RIGHT_PAREN)) {
        do {
            bool isVariadic = false;
            if (match({TokenType::DOT_DOT_DOT})) {
                isVariadic = true;
            }

            Token paramName = consume(TokenType::IDENTIFIER, "Expect parameter name.");
            
            std::string type = "any";
            if (match({TokenType::COLON})) {
                type = parseType();
            }

            std::unique_ptr<Expr> defaultValue = nullptr;
            if (match({TokenType::EQUAL})) {
                defaultValue = expression();
            }

            parameters.push_back(Parameter(paramName, type, std::move(defaultValue), isVariadic));
        } while (match({TokenType::COMMA}));
    }
    consume(TokenType::RIGHT_PAREN, "Expect ')' after parameters.");

    std::string returnType = "void";
    // Support both `fn foo() int {` and `fn foo(): int {` syntax
    if (match({TokenType::COLON})) {
        // Colon-style return type: `fn foo(): int`
        returnType = parseType();
    } else if (isTypeStart()) {
        // Optional return type parsing without colon if it's just the type
        returnType = parseType();
    }

    // Expression body: `fn greet(name: string) string => "Hello, ${name}!";`
    if (match({TokenType::ARROW})) {
        Token arrow = previous();
        std::unique_ptr<Expr> value = expression();
        consume(TokenType::SEMICOLON, "Expect ';' after expression-bodied " + kind + ".");
        std::vector<std::unique_ptr<Stmt>> exprBody;
        exprBody.push_back(std::make_unique<ReturnStmt>(Token{TokenType::RETURN, "return", arrow.line, arrow.column, arrow.file}, std::move(value)));
        auto exprBodyPtr = std::make_unique<std::vector<std::unique_ptr<Stmt>>>(std::move(exprBody));
        auto func = std::make_unique<FunctionDecl>(name, std::move(parameters), returnType, std::move(exprBodyPtr), isPublic, isAsync);
        func->isExpressionBody = true;
        func->documentation = std::move(ownDoc);
        return func;
    }

    // Check for interface method (no body, just semicolon)
    if (check(TokenType::SEMICOLON)) {
        consume(TokenType::SEMICOLON, "Expect ';' after interface method signature.");
        // Return function declaration with null body (interface method)
        auto func = std::make_unique<FunctionDecl>(name, std::move(parameters), returnType, nullptr, isPublic, isAsync);
        func->documentation = std::move(ownDoc);
        return func;
    }

    consume(TokenType::LEFT_BRACE, "Expect '{' before " + kind + " body.");
    std::vector<std::unique_ptr<Stmt>> body;
    while (!check(TokenType::RIGHT_BRACE) && !isAtEnd()) {
        body.push_back(declaration());
    }
    consume(TokenType::RIGHT_BRACE, "Expect '}' after " + kind + " body.");

    auto bodyPtr = std::make_unique<std::vector<std::unique_ptr<Stmt>>>(std::move(body));
    auto func = std::make_unique<FunctionDecl>(name, std::move(parameters), returnType, std::move(bodyPtr), isPublic, isAsync);
    func->documentation = std::move(ownDoc);
    return func;
}

std::unique_ptr<Stmt> Parser::classDeclaration() {
    // Taken now: what is parsed inside the declaration has doc comments of its own
    std::unique_ptr<DocComment> ownDoc = takePendingDoc();
    bool isInterface = previous().type == TokenType::INTERFACE;
    Token name = consume(TokenType::IDENTIFIER, "Expect class name.");

    // Skip generic type parameters if present (e.g., <T, E>)
    if (match({TokenType::LESS})) {
        int depth = 1;
        while (depth > 0 && !isAtEnd()) {
            if (match({TokenType::LESS})) {
                depth++;
            } else if (match({TokenType::GREATER})) {
                depth--;
            } else if (match({TokenType::RIGHT_SHIFT})) {
                depth -= 2; // `>>` closes two generic levels
            } else {
                advance();
            }
        }
    }

    std::unique_ptr<VariableExpr> superclass = nullptr;
    std::vector<Token> interfaces;
    if (match({TokenType::COLON})) {
        consume(TokenType::IDENTIFIER, "Expect superclass name.");
        superclass = std::make_unique<VariableExpr>(previous());
        // class C : Base, P, Q   (at most one of them a class, the rest interfaces)
        while (match({TokenType::COMMA})) {
            interfaces.push_back(consume(TokenType::IDENTIFIER, "Expect interface name after ','."));
        }
    }

    consume(TokenType::LEFT_BRACE, "Expect '{' before class body.");

    std::vector<std::unique_ptr<Stmt>> methods;
    while (!check(TokenType::RIGHT_BRACE) && !isAtEnd()) {
        consumeDocComment();
        // Modifiers, in any order: `pub` or `private` (private is the default, stated
        // explicitly), `override` (a parent class or interface must have the method;
        // checked later) and `async`. `private` and `override` are ordinary words
        // elsewhere, so they count only when a member follows.
        bool isPublic = false;
        bool isOverride = false;
        bool isAsync = false;
        bool hasVisibility = false;
        for (;;) {
            TokenType next = peekTypeAt(1);
            bool memberFollows = next == TokenType::FN || next == TokenType::VAR || next == TokenType::VAL ||
                                 next == TokenType::CONSTRUCTOR || next == TokenType::PUB || next == TokenType::ASYNC ||
                                 (next == TokenType::IDENTIFIER && current + 1 < static_cast<int>(tokens.size()) &&
                                  (tokens[current + 1].lexeme == "override" || tokens[current + 1].lexeme == "private"));
            if (check(TokenType::PUB) && !hasVisibility) {
                advance();
                isPublic = true;
                hasVisibility = true;
            } else if (checkWord("private") && !hasVisibility && memberFollows) {
                advance();
                hasVisibility = true;
            } else if (checkWord("override") && !isOverride && memberFollows) {
                advance();
                isOverride = true;
            } else if (check(TokenType::ASYNC) && !isAsync && next == TokenType::FN) {
                advance();
                isAsync = true;
            } else {
                break;
            }
        }

        if (match({TokenType::VAR, TokenType::VAL})) {
            methods.push_back(varDeclaration(isPublic));
        } else if (match({TokenType::FN})) {
             auto method = fnDeclaration("method", isPublic, isAsync);
             if (auto* function = dynamic_cast<FunctionDecl*>(method.get())) function->isOverride = isOverride;
             methods.push_back(std::move(method));
        } else if (match({TokenType::CONSTRUCTOR})) {
            // Parse constructor as a special function named "constructor"
            Token ctorName = previous(); // "constructor" keyword
            std::unique_ptr<DocComment> ctorDoc = takePendingDoc();
            consume(TokenType::LEFT_PAREN, "Expect '(' after constructor.");

            std::vector<Parameter> parameters;

            if (!check(TokenType::RIGHT_PAREN)) {
                do {
                    Token param = consume(TokenType::IDENTIFIER, "Expect parameter name.");
                    
                    std::string paramType = "any";
                    if (match({TokenType::COLON})) {
                        paramType = parseType();
                    }

                    std::unique_ptr<Expr> defaultValue = nullptr;
                    if (match({TokenType::EQUAL})) {
                        defaultValue = expression();
                    }

                    parameters.push_back(Parameter(param, paramType, std::move(defaultValue), false));
                } while (match({TokenType::COMMA}));
            }

            consume(TokenType::RIGHT_PAREN, "Expect ')' after parameters.");

            // Constructors don't have return types
            std::string returnType = "void";

            // Parse constructor body
            consume(TokenType::LEFT_BRACE, "Expect '{' before constructor body.");
            auto body = std::make_unique<std::vector<std::unique_ptr<Stmt>>>();
            while (!check(TokenType::RIGHT_BRACE) && !isAtEnd()) {
                body->push_back(declaration());
            }
            consume(TokenType::RIGHT_BRACE, "Expect '}' after constructor body.");

            // Create a FunctionDecl with name "constructor"
            auto ctor = std::make_unique<FunctionDecl>(ctorName, std::move(parameters), returnType, std::move(body), true);
            ctor->documentation = std::move(ctorDoc);
            methods.push_back(std::move(ctor));
        } else if (match({TokenType::SEMICOLON})) {
            // A stray ';' between members
        } else {
            Token found = advance(); // Step over it so the error is reported once
            throw ParseError("Expect a field (var/val), a method (fn) or a constructor in the body of '" +
                             name.lexeme + "'. Found: " + found.lexeme, found.line, found.column);
        }
    }
    consume(TokenType::RIGHT_BRACE, "Expect '}' after class body.");

    auto cls = std::make_unique<ClassDecl>(name, std::move(superclass), std::move(methods));
    cls->interfaces = std::move(interfaces);
    cls->isInterface = isInterface;
    cls->documentation = std::move(ownDoc);
    return cls;
}

std::unique_ptr<Stmt> Parser::structDeclaration() {
    Token name = consume(TokenType::IDENTIFIER, "Expect struct name.");
    skipTypeParameters(); // struct Pair<T> { ... }
    consume(TokenType::LEFT_BRACE, "Expect '{' before struct body.");

    std::vector<std::unique_ptr<Stmt>> methods; // Structs fields are VarDecls

    while (!check(TokenType::RIGHT_BRACE) && !isAtEnd()) {
        bool isPublic = true; // Struct fields are public by default
        if (match({TokenType::PUB})) {
            isPublic = true;
        }

        Token fieldName = consume(TokenType::IDENTIFIER, "Expect field name.");
        consume(TokenType::COLON, "Expect ':' after field name.");
        std::string typeName = parseType();
        // Fields end with ';'. A ',' separator is accepted too (and nothing before the closing '}').
        if (!match({TokenType::SEMICOLON}) && !match({TokenType::COMMA}) && !check(TokenType::RIGHT_BRACE)) {
            consume(TokenType::SEMICOLON, "Expect ';' after field declaration.");
        }

        // Create a VarDecl for the field
        // Fields in structs are mutable by default in this implementation context
        auto varDecl = std::make_unique<VarDecl>(fieldName, typeName, nullptr, true, isPublic); 
        methods.push_back(std::move(varDecl));
    }

    consume(TokenType::RIGHT_BRACE, "Expect '}' after struct body.");

    // Reuse ClassDecl for structs as they are handled similarly in runtime
    auto decl = std::make_unique<ClassDecl>(name, nullptr, std::move(methods));
    decl->isStruct = true;
    return decl;
}

std::unique_ptr<Stmt> Parser::enumDeclaration() {
    // Taken now: what is parsed inside the declaration has doc comments of its own
    std::unique_ptr<DocComment> ownDoc = takePendingDoc();
    Token name = consume(TokenType::IDENTIFIER, "Expect enum name.");
    skipTypeParameters(); // enum Maybe<T> { ... }

    consume(TokenType::LEFT_BRACE, "Expect '{' before enum body.");

    std::vector<Token> values;
    std::vector<std::vector<Parameter>> payloads;
    while (!check(TokenType::RIGHT_BRACE) && !isAtEnd()) {
        Token valueName = consume(TokenType::IDENTIFIER, "Expect enum value name.");
        values.push_back(valueName);

        // Optional payload: Custom(r: int, g: int, b: int)
        std::vector<Parameter> payload;
        if (match({TokenType::LEFT_PAREN})) {
            if (!check(TokenType::RIGHT_PAREN)) {
                do {
                    Token fieldName = consumeMemberName("Expect payload field name.");
                    std::string fieldType = "any";
                    if (match({TokenType::COLON})) {
                        fieldType = parseType();
                    }
                    payload.push_back(Parameter(fieldName, fieldType));
                } while (match({TokenType::COMMA}));
            }
            consume(TokenType::RIGHT_PAREN, "Expect ')' after enum payload fields.");
        }
        payloads.push_back(std::move(payload));

        // Allow optional comma after each value
        if (!check(TokenType::RIGHT_BRACE)) {
            if (!match({TokenType::COMMA})) {
                // Comma is optional before closing brace or between values
                // If next token is not }, it's an error
                if (!check(TokenType::RIGHT_BRACE)) {
                    throw ParseError("Expect ',' or '}' after enum value.", peek().line, peek().column);
                }
            }
        }
    }

    consume(TokenType::RIGHT_BRACE, "Expect '}' after enum body.");

    auto enumDecl = std::make_unique<EnumDecl>(name, std::move(values), std::move(payloads));
    enumDecl->documentation = std::move(ownDoc);
    return enumDecl;
}

std::unique_ptr<Stmt> Parser::typeAliasDeclaration() {
    // Taken now: what is parsed inside the declaration has doc comments of its own
    std::unique_ptr<DocComment> ownDoc = takePendingDoc();
    // type Handler = Function<Request, Response, void>;
    Token name = consume(TokenType::IDENTIFIER, "Expect type alias name.");
    consume(TokenType::EQUAL, "Expect '=' after type alias name.");
    std::string aliasedType = parseType();
    consume(TokenType::SEMICOLON, "Expect ';' after type alias.");

    auto typeAlias = std::make_unique<TypeAliasDecl>(name, aliasedType);
    typeAlias->documentation = std::move(ownDoc);
    return typeAlias;
}

std::unique_ptr<Stmt> Parser::packageDeclaration() {
    // Taken now: what is parsed inside the declaration has doc comments of its own
    std::unique_ptr<DocComment> ownDoc = takePendingDoc();
    // Allow 'async' (a keyword) as a package name: std/async declares `package async;`
    Token name;
    if (check(TokenType::ASYNC)) {
        name = advance();
        name.type = TokenType::IDENTIFIER;
    } else {
        name = consume(TokenType::IDENTIFIER, "Expect package name.");
    }
    // Dotted package paths (`package std.fs;`): the package is known by its last segment
    while (match({TokenType::DOT})) {
        name = consumeMemberName("Expect package name after '.'.");
    }
    // Package declarations don't use braces in Go-style
    // Just consume semicolon or newline
    // For now, keep compatibility with old block-style
    if (check(TokenType::LEFT_BRACE)) {
        consume(TokenType::LEFT_BRACE, "Expect '{' before package body.");
        std::vector<std::unique_ptr<Stmt>> body;
        while (!check(TokenType::RIGHT_BRACE) && !isAtEnd()) {
            body.push_back(declaration());
        }
        consume(TokenType::RIGHT_BRACE, "Expect '}' after package body.");
        auto pkg = std::make_unique<PackageDecl>(name, std::move(body));
        pkg->documentation = std::move(ownDoc);
        return pkg;
    }
    // Go-style: package declaration at top, no braces
    // Consume the semicolon if present
    if (check(TokenType::SEMICOLON)) {
        advance(); // consume the semicolon
    }
    
    // Parse the rest of the file as the package body
    std::vector<std::unique_ptr<Stmt>> body;
    while (!isAtEnd()) {
        body.push_back(declaration());
    }

    auto pkg = std::make_unique<PackageDecl>(name, std::move(body));
    pkg->documentation = std::move(ownDoc);
    return pkg;
}

std::unique_ptr<Stmt> Parser::useStatement() {
    Token moduleName;
    std::vector<Token> symbols;
    // Allow 'async' keyword as a module name
    if (check(TokenType::ASYNC)) {
        moduleName = advance();
    } else {
        moduleName = consume(TokenType::IDENTIFIER, "Expect module name after 'use'.");
    }

    // Dotted module paths: `use net.http;`, `use encoding.json;`
    // The module is searched as "net/http" and bound under its last segment ("http").
    while (match({TokenType::DOT})) {
        // `use math.{sqrt, PI};` also makes the listed names usable without the prefix
        if (match({TokenType::LEFT_BRACE})) {
            std::string module = moduleName.lexeme.substr(moduleName.lexeme.rfind('/') + 1);
            if (!check(TokenType::RIGHT_BRACE)) {
                do {
                    Token symbol = consumeMemberName("Expect a name in the import list.");
                    importedNames[symbol.lexeme] = module;
                    symbols.push_back(symbol);
                } while (match({TokenType::COMMA}));
            }
            consume(TokenType::RIGHT_BRACE, "Expect '}' after the import list.");
            break;
        }
        Token part = consumeMemberName("Expect module name after '.'.");
        moduleName.lexeme += "/" + part.lexeme;
    }

    // `use math as m;` : m.sqrt(x) means math.sqrt(x) in this file
    if (match({TokenType::AS})) {
        Token alias = consume(TokenType::IDENTIFIER, "Expect a name after 'as'.");
        moduleAliases[alias.lexeme] = moduleName.lexeme.substr(moduleName.lexeme.rfind('/') + 1);
    }

    // Consume the semicolon if present (Go-style allows omitting it)
    if (check(TokenType::SEMICOLON)) {
        advance();
    }

    auto use = std::make_unique<UseStmt>(moduleName);
    use->symbols = std::move(symbols);
    return use;
}

// --- Statements ---

std::unique_ptr<Stmt> Parser::statement() {
    if (match({TokenType::IF})) return ifStatement();
    if (match({TokenType::WHILE})) return whileStatement();
    if (match({TokenType::FOR})) return forStatement();
    if (match({TokenType::RETURN})) return returnStatement();
    if (match({TokenType::BREAK})) return breakStatement();
    if (match({TokenType::CONTINUE})) return continueStatement();
    if (match({TokenType::DEFER})) return deferStatement();
    // `select { ... }` is the statement; `select(...)` is a call to a function named select
    if (check(TokenType::SELECT) && peekTypeAt(1) != TokenType::LEFT_PAREN) {
        advance();
        return selectStatement();
    }
    // if (match({TokenType::WHEN})) return whenStatement(); // Handled as expression statement now
    if (match({TokenType::LEFT_BRACE})) return block();

    // Contextual keywords (plain identifiers to the lexer)
    if (checkWord("loop") && peekTypeAt(1) == TokenType::LEFT_BRACE) {
        // loop { ... }  ==  while true { ... }
        Token keyword = advance();
        advance(); // {
        std::unique_ptr<Stmt> body = block();
        return std::make_unique<WhileStmt>(std::make_unique<LiteralExpr>("true", TokenType::TRUE), std::move(body), true);
    }
    if (checkWord("try") && peekTypeAt(1) == TokenType::LEFT_BRACE) {
        advance();
        return tryStatement();
    }
    if (checkWord("throw") && peekTypeAt(1) != TokenType::DOT && peekTypeAt(1) != TokenType::EQUAL &&
        peekTypeAt(1) != TokenType::SEMICOLON && peekTypeAt(1) != TokenType::LEFT_PAREN) {
        // throw <expr>;
        Token keyword = advance();
        std::unique_ptr<Expr> value = expression();
        consume(TokenType::SEMICOLON, "Expect ';' after throw value.");
        return std::make_unique<ExpressionStmt>(std::make_unique<ThrowExpr>(keyword, std::move(value)));
    }
    if (checkWord("go") && (peekTypeAt(1) == TokenType::FN || peekTypeAt(1) == TokenType::IDENTIFIER ||
                            peekTypeAt(1) == TokenType::THIS)) {
        // go fn() { ... };   /   go worker(ch);
        Token keyword = advance();
        std::unique_ptr<Expr> target = expression();
        consume(TokenType::SEMICOLON, "Expect ';' after go statement.");
        // `go f(x)` runs the call in the new goroutine: wrap it in a zero-argument closure.
        // `go fn() { ... }` (a function value) is spawned directly.
        if (dynamic_cast<LambdaExpr*>(target.get()) == nullptr) {
            std::vector<std::unique_ptr<Stmt>> stmts;
            stmts.push_back(std::make_unique<ExpressionStmt>(std::move(target)));
            auto thunk = std::make_unique<LambdaExpr>(std::vector<Token>{}, std::make_unique<BlockStmt>(std::move(stmts)));
            thunk->spawnsCall = true;
            target = std::move(thunk);
        }
        return std::make_unique<GoStmt>(keyword, std::move(target));
    }

    return expressionStatement();
}

std::unique_ptr<Stmt> Parser::tryStatement() {
    // try { ... } catch (e: Error) { ... } [finally { ... }]
    // Also accepted: catch (e) { ... }, catch e { ... }, catch { ... }
    Token keyword = previous();
    consume(TokenType::LEFT_BRACE, "Expect '{' after 'try'.");
    std::unique_ptr<Stmt> tryBlock = block();
    auto stmt = std::make_unique<TryStmt>(keyword, std::move(tryBlock));

    // `catch` is a contextual keyword: a clause is `catch (`, `catch {` or `catch name {`
    while (checkWord("catch") && (peekTypeAt(1) == TokenType::LEFT_PAREN || peekTypeAt(1) == TokenType::LEFT_BRACE ||
                                  (peekTypeAt(1) == TokenType::IDENTIFIER && peekTypeAt(2) == TokenType::LEFT_BRACE))) {
        advance();
        CatchClause clause;
        clause.variable = Token{TokenType::IDENTIFIER, "", keyword.line, keyword.column, keyword.file};
        bool paren = match({TokenType::LEFT_PAREN});
        if (check(TokenType::IDENTIFIER)) {
            clause.variable = advance();
            if (match({TokenType::COLON})) {
                clause.type = parseType();
            }
        }
        if (paren) consume(TokenType::RIGHT_PAREN, "Expect ')' after catch parameter.");
        consume(TokenType::LEFT_BRACE, "Expect '{' before catch body.");
        clause.block = block();
        stmt->catches.push_back(std::move(clause));
    }
    if (checkWord("finally") && peekTypeAt(1) == TokenType::LEFT_BRACE) {
        advance();
        advance(); // {
        stmt->finallyBlock = block();
    }
    if (stmt->catches.empty() && !stmt->finallyBlock) {
        throw ParseError("Expect 'catch' or 'finally' after try block.", peek().line, peek().column);
    }
    return stmt;
}

std::unique_ptr<Expr> Parser::whenExpression() {
    Token keyword = previous();
    // when value { ... }     (documented form)
    // when (value) { ... }   (parenthesised subject; parses as a grouping expression)
    // when { cond -> ... }   (no subject: each case is a boolean condition)
    std::unique_ptr<Expr> condition = nullptr;
    if (!check(TokenType::LEFT_BRACE)) {
        if (check(TokenType::LEFT_PAREN) && peekTypeAt(1) == TokenType::RIGHT_PAREN) {
            // when () { ... } : explicit empty subject
            advance();
            advance();
        } else {
            condition = headExpression();
        }
    }

    consume(TokenType::LEFT_BRACE, "Expect '{' before when body.");

    std::vector<WhenCase> cases;

    while (!check(TokenType::RIGHT_BRACE) && !isAtEnd()) {
        // Case syntax:
        //   value -> statement/block
        //   value1, value2 -> ...
        //   in low..high -> ...        (range membership, inclusive of both ends)
        //   is Type -> ...             (runtime type test)
        //   else -> statement/block
        std::vector<std::unique_ptr<Expr>> caseConditions;
        std::unique_ptr<Expr> guard;
        bool isElse = false;

        if (match({TokenType::ELSE})) {
            isElse = true;
            consume(TokenType::ARROW, "Expect '->' after 'else'.");
        } else {
            do {
                TokenType next = peekTypeAt(1);
                bool wordIsOperand = (next == TokenType::ARROW || next == TokenType::COMMA);
                if (checkWord("in") && !wordIsOperand) {
                    Token op = advance();
                    std::unique_ptr<Expr> rangeExpr = range();
                    caseConditions.push_back(std::make_unique<UnaryExpr>(op, std::move(rangeExpr)));
                } else if (checkWord("is") && !wordIsOperand) {
                    Token op = advance();
                    Token typeTok = peek();
                    std::string typeName = parseType();
                    typeTok.type = TokenType::IDENTIFIER;
                    typeTok.lexeme = typeName;
                    caseConditions.push_back(std::make_unique<UnaryExpr>(op, std::make_unique<VariableExpr>(typeTok)));
                } else {
                    caseConditions.push_back(expression());
                }
            } while (match({TokenType::COMMA}));

            // Guard: `pattern if condition -> ...`
            if (match({TokenType::IF})) {
                guard = expression();
            }
            consume(TokenType::ARROW, "Expect '->' after case conditions.");
        }

        // Parse body: a block, or a single statement. An expression ends with ';', ',',
        // the end of the line or the closing brace; other statements with ';'
        std::unique_ptr<Stmt> body;
        if (match({TokenType::LEFT_BRACE})) {
            body = block();
            // Tolerate an optional separator after a block body
            if (check(TokenType::COMMA) || check(TokenType::SEMICOLON)) advance();
        } else {
            whenArmBody = true;
            body = statement();
            whenArmBody = false;
        }

        cases.push_back(WhenCase(std::move(caseConditions), std::move(body), isElse));
        cases.back().guard = std::move(guard);
    }

    consume(TokenType::RIGHT_BRACE, "Expect '}' after when body.");

    auto when = std::make_unique<WhenExpr>(std::move(condition), std::move(cases));
    when->keyword = keyword;
    return when;
}

// Parses the head expression of if/while/for/when, where a '{' always starts the
// body and never a struct initializer (`if done {}` must not parse as `done {}`).
std::unique_ptr<Expr> Parser::headExpression() {
    bool saved = noStructInit;
    noStructInit = true;
    try {
        std::unique_ptr<Expr> expr = expression();
        noStructInit = saved;
        return expr;
    } catch (...) {
        noStructInit = saved;
        throw;
    }
}

std::unique_ptr<Expr> Parser::parseInterpolatedString(const std::string& template_str) {
    std::vector<InterpolatedPart> parts;
    std::string currentLiteral;
    size_t i = 0;

    while (i < template_str.size()) {
        if (template_str[i] == '$' && i + 1 < template_str.size()) {
            // Check for interpolation
            if (template_str[i + 1] == '{') {
                // ${expression} syntax
                if (!currentLiteral.empty()) {
                    parts.push_back(InterpolatedPart(currentLiteral));
                    currentLiteral.clear();
                }

                i += 2; // Skip "${"
                std::string exprStr;
                int braceCount = 1;
                while (i < template_str.size() && braceCount > 0) {
                    if (template_str[i] == '"') {
                        // Skip over a nested string literal so its braces are not counted
                        exprStr += template_str[i++];
                        while (i < template_str.size() && template_str[i] != '"') {
                            if (template_str[i] == '\\' && i + 1 < template_str.size()) exprStr += template_str[i++];
                            exprStr += template_str[i++];
                        }
                        if (i < template_str.size()) exprStr += template_str[i++];
                        continue;
                    }
                    if (template_str[i] == '{') braceCount++;
                    else if (template_str[i] == '}') braceCount--;
                    if (braceCount > 0) exprStr += template_str[i];
                    i++;
                }

                // Parse the expression string
                Lexer exprLexer(exprStr, "<interpolation>");
                auto exprTokens = exprLexer.scanTokens();
                Parser exprParser(exprTokens);
                exprParser.moduleAliases = moduleAliases; // `use strings as text;` holds in here too
                auto expr = exprParser.parseExpression();
                if (expr) {
                    parts.push_back(InterpolatedPart(std::move(expr)));
                }
            } else if (isalpha(template_str[i + 1]) || template_str[i + 1] == '_') {
                // $identifier syntax
                if (!currentLiteral.empty()) {
                    parts.push_back(InterpolatedPart(currentLiteral));
                    currentLiteral.clear();
                }

                i++; // Skip "$"
                std::string identifier;
                while (i < template_str.size() && (isalnum(template_str[i]) || template_str[i] == '_')) {
                    identifier += template_str[i];
                    i++;
                }

                // Create a VariableExpr for the identifier
                Token varToken;
                varToken.type = TokenType::IDENTIFIER;
                varToken.lexeme = identifier;
                varToken.line = previous().line;
                varToken.column = previous().column;
                varToken.file = previous().file;
                parts.push_back(InterpolatedPart(std::make_unique<VariableExpr>(varToken)));
            } else {
                currentLiteral += template_str[i];
                i++;
            }
        } else {
            currentLiteral += template_str[i];
            i++;
        }
    }

    if (!currentLiteral.empty()) {
        parts.push_back(InterpolatedPart(currentLiteral));
    }

    return std::make_unique<InterpolatedStringExpr>(std::move(parts));
}

std::unique_ptr<Stmt> Parser::ifStatement() {
    std::unique_ptr<Expr> condition = headExpression();

    std::unique_ptr<Stmt> thenBranch = statement();
    std::unique_ptr<Stmt> elseBranch = nullptr;

    if (match({TokenType::ELSE})) {
        elseBranch = statement();
    }

    return std::make_unique<IfStmt>(std::move(condition), std::move(thenBranch), std::move(elseBranch));
}

std::unique_ptr<Stmt> Parser::whileStatement() {
    std::unique_ptr<Expr> condition = headExpression();
    std::unique_ptr<Stmt> body = statement();
    return std::make_unique<WhileStmt>(std::move(condition), std::move(body));
}

std::unique_ptr<Stmt> Parser::forStatement() {
    // Parse: for (val|var) variable (: type)? in iterable { body }

    // Check for val or var (optional — defaults to val/immutable if omitted)
    bool isMutable = false;
    if (match({TokenType::VAR})) {
        isMutable = true;
    } else if (match({TokenType::VAL})) {
        isMutable = false;
    }
    // If neither val nor var, default to immutable (e.g., "for i in 0..10")

    // Get variable name
    Token variable = consume(TokenType::IDENTIFIER, "Expect variable name in for loop.");

    // Optional type annotation
    std::string varType = "";
    if (match({TokenType::COLON})) {
        varType = parseType();
    }

    // Expect 'in' keyword
    if (!match({TokenType::IDENTIFIER})) {
        throw ParseError("Expect 'in' keyword in for loop", peek().line, peek().column);
    }
    if (previous().lexeme != "in") {
        throw ParseError("Expect 'in' keyword in for loop, got '" + previous().lexeme + "'", previous().line, previous().column);
    }

    // Parse iterable expression
    std::unique_ptr<Expr> iterable = headExpression();

    // Parse loop body
    std::unique_ptr<Stmt> body = statement();

    return std::make_unique<ForStmt>(variable, isMutable, varType, std::move(iterable), std::move(body));
}

std::unique_ptr<Stmt> Parser::returnStatement() {
    Token keyword = previous();
    std::unique_ptr<Expr> value = nullptr;
    if (!check(TokenType::SEMICOLON)) {
        value = expression();
    }
    consume(TokenType::SEMICOLON, "Expect ';' after return value.");
    return std::make_unique<ReturnStmt>(keyword, std::move(value));
}

std::unique_ptr<Stmt> Parser::breakStatement() {
    Token keyword = previous();
    consume(TokenType::SEMICOLON, "Expect ';' after 'break'.");
    return std::make_unique<BreakStmt>(keyword);
}

std::unique_ptr<Stmt> Parser::continueStatement() {
    Token keyword = previous();
    consume(TokenType::SEMICOLON, "Expect ';' after 'continue'.");
    return std::make_unique<ContinueStmt>(keyword);
}

std::unique_ptr<Stmt> Parser::deferStatement() {
    Token keyword = previous();
    // Parse the deferred statement (typically a function call)
    std::unique_ptr<Stmt> stmt = statement();
    return std::make_unique<DeferStmt>(keyword, std::move(stmt));
}

std::unique_ptr<Stmt> Parser::selectStatement() {
    Token keyword = previous();
    consume(TokenType::LEFT_BRACE, "Expect '{' after 'select'.");

    std::vector<SelectCase> cases;

    while (!check(TokenType::RIGHT_BRACE) && !isAtEnd()) {
        // Parse case keyword or default
        if (match({TokenType::CASE})) {
            // Parse channel operation: var <- channel (receive) or channel <- value (send)
            Token variable = Token{TokenType::IDENTIFIER, "", 0, 0, ""};
            std::unique_ptr<Expr> channel = nullptr;
            std::unique_ptr<Expr> sendValue = nullptr;
            SelectCase::Kind kind;

            // Try to parse: identifier <- expr (receive) or expr <- expr (send)
            std::unique_ptr<Expr> leftExpr = logicOr();

            if (match({TokenType::LEFT_ARROW})) {
                // This could be either receive or send depending on left side
                // If left is a simple identifier, it's receive: var <- channel
                // Otherwise it's send: channel <- value
                if (auto* varExpr = dynamic_cast<VariableExpr*>(leftExpr.get())) {
                    // Receive: var <- channel
                    kind = SelectCase::Kind::RECEIVE;
                    variable = varExpr->name;
                    channel = logicOr();
                } else {
                    // Send: channel <- value
                    kind = SelectCase::Kind::SEND;
                    channel = std::move(leftExpr);
                    sendValue = logicOr();
                }
            } else {
                // Just an expression (probably a method call like channel.receive())
                kind = SelectCase::Kind::RECEIVE;
                channel = std::move(leftExpr);
            }

            consume(TokenType::COLON, "Expect ':' after select case.");

            // Parse case body - can be a block or a single statement
            std::unique_ptr<Stmt> body;
            if (check(TokenType::LEFT_BRACE)) {
                advance();
                body = block();
            } else {
                body = statement();
            }

            cases.push_back(SelectCase(kind, variable, std::move(channel), std::move(sendValue), std::move(body)));
        } else if (match({TokenType::ELSE})) {
            // Default case
            consume(TokenType::COLON, "Expect ':' after 'else' in select.");

            std::unique_ptr<Stmt> body;
            if (check(TokenType::LEFT_BRACE)) {
                advance();
                body = block();
            } else {
                body = statement();
            }

            Token emptyVar{TokenType::IDENTIFIER, "", keyword.line, keyword.column, keyword.file};
            cases.push_back(SelectCase(SelectCase::Kind::DEFAULT, emptyVar, nullptr, nullptr, std::move(body)));
        } else {
            throw ParseError("Expect 'case' or 'else' in select statement. Found: " + peek().lexeme, peek().line, peek().column);
        }
    }

    consume(TokenType::RIGHT_BRACE, "Expect '}' after select cases.");
    return std::make_unique<SelectStmt>(keyword, std::move(cases));
}

std::unique_ptr<Stmt> Parser::block() {
    std::vector<std::unique_ptr<Stmt>> statements;
    while (!check(TokenType::RIGHT_BRACE) && !isAtEnd()) {
        statements.push_back(declaration());
    }
    consume(TokenType::RIGHT_BRACE, "Expect '}' after block.");
    return std::make_unique<BlockStmt>(std::move(statements));
}

std::unique_ptr<Stmt> Parser::expressionStatement() {
    bool armBody = whenArmBody;
    whenArmBody = false;
    bool startsWithWhen = check(TokenType::WHEN);
    std::unique_ptr<Expr> expr = expression();
    if (startsWithWhen && dynamic_cast<WhenExpr*>(expr.get())) {
        // `when ... { }` used as a statement ends at its closing brace; ';' is optional
        match({TokenType::SEMICOLON});
        return std::make_unique<ExpressionStmt>(std::move(expr));
    }
    // `i++;` and `i--;` are statements, not expressions: `x = i++` does not parse, so
    // there is no pre/post-increment distinction to get wrong. The node is a BinaryExpr
    // with the ++/-- token as operator and the literal 1 as right operand.
    if (match({TokenType::PLUS_PLUS, TokenType::MINUS_MINUS})) {
        Token op = previous();
        if (!isAssignmentTarget(expr.get())) {
            throw ParseError("'" + op.lexeme + "' needs a variable, a field (a.b) or an element (a[i]).",
                             op.line, op.column);
        }
        expr = std::make_unique<BinaryExpr>(std::move(expr), op,
                                            std::make_unique<LiteralExpr>("1", TokenType::NUMBER));
    }
    if (armBody && !check(TokenType::SEMICOLON)) {
        // The body of a `when` arm also ends at a ',', at the end of its line, or at the
        // brace that closes the `when`
        if (match({TokenType::COMMA}) || check(TokenType::RIGHT_BRACE) || peek().line > previous().line) {
            return std::make_unique<ExpressionStmt>(std::move(expr));
        }
    }
    consume(TokenType::SEMICOLON, "Expect ';' after expression.");
    return std::make_unique<ExpressionStmt>(std::move(expr));
}

// --- Expressions ---

std::unique_ptr<Expr> Parser::expression() {
    return assignment();
}

std::unique_ptr<Expr> Parser::assignment() {
    std::unique_ptr<Expr> expr = range(); 

    // Ternary conditional: cond ? a : b  (the same node as `if (c) a else b`)
    if (match({TokenType::QUESTION})) {
        Token q = previous();
        std::unique_ptr<Expr> thenExpr = assignment();
        consume(TokenType::COLON, "Expect ':' in conditional expression.");
        std::unique_ptr<Expr> elseExpr = assignment();
        return std::make_unique<IfExpr>(q, std::move(expr), std::move(thenExpr), std::move(elseExpr));
    }

    if (match({TokenType::EQUAL, TokenType::PLUS_EQUAL, TokenType::MINUS_EQUAL, TokenType::STAR_EQUAL,
               TokenType::SLASH_EQUAL, TokenType::PERCENT_EQUAL})) {
        Token equals = previous();
        if (!isAssignmentTarget(expr.get())) {
            throw ParseError("Invalid assignment target: '" + equals.lexeme +
                             "' needs a variable, a field (a.b) or an element (a[i]) on its left.",
                             equals.line, equals.column);
        }
        std::unique_ptr<Expr> value = assignment(); // Right-associative

        // In a full compiler, we'd check if 'expr' is a valid assignment target (VariableExpr)
        // For AST generation, we can just return a BinaryExpr or specialized AssignExpr
        // For now, treat as BinaryExpr to keep it simple, or cast.
        return std::make_unique<BinaryExpr>(std::move(expr), equals, std::move(value));
    }
    return expr;
}

// Something that can be assigned to: a variable, a field access, or an indexed element.
bool Parser::isAssignmentTarget(Expr* expr) {
    if (dynamic_cast<VariableExpr*>(expr)) return true;
    if (dynamic_cast<IndexExpr*>(expr)) return true;
    if (auto* binary = dynamic_cast<BinaryExpr*>(expr)) {
        return binary->op.type == TokenType::DOT && dynamic_cast<VariableExpr*>(binary->right.get());
    }
    return false;
}

std::unique_ptr<Expr> Parser::range() {
    std::unique_ptr<Expr> expr = pipe();
    // a..b excludes b, a..=b includes it; `a downTo b` counts down and includes b.
    // Any of them may be followed by `step n` (n > 0).
    bool isRange = false, inclusive = false, descending = false;
    Token op = peek();
    std::unique_ptr<Expr> right;
    if (match({TokenType::DOT_DOT, TokenType::DOT_DOT_EQUAL})) {
        op = previous();
        inclusive = op.type == TokenType::DOT_DOT_EQUAL;
        right = pipe();
        isRange = true;
    } else if (checkWord("downTo")) {
        op = advance();
        inclusive = true;
        descending = true;
        right = pipe();
        isRange = true;
    }
    if (!isRange) return expr;

    std::unique_ptr<Expr> step;
    if (checkWord("step")) {
        advance();
        step = pipe();
    }
    if (!descending && !step) {
        return std::make_unique<BinaryExpr>(std::move(expr), op, std::move(right));
    }
    if (!step) step = std::make_unique<LiteralExpr>("1", TokenType::NUMBER);
    return std::make_unique<SteppedRangeExpr>(op, std::move(expr), std::move(right), std::move(step), inclusive,
                                              descending);
}

std::unique_ptr<Expr> Parser::pipe() {
    std::unique_ptr<Expr> expr = logicOr();
    while (match({TokenType::PIPE})) {
        Token op = previous();
        std::unique_ptr<Expr> right = logicOr();
        expr = std::make_unique<BinaryExpr>(std::move(expr), op, std::move(right));
    }
    return expr;
}

std::unique_ptr<Expr> Parser::logicOr() {
    std::unique_ptr<Expr> expr = logicAnd();
    while (match({TokenType::OR})) {
        Token op = previous();
        std::unique_ptr<Expr> right = logicAnd();
        expr = std::make_unique<BinaryExpr>(std::move(expr), op, std::move(right));
    }
    return expr;
}

std::unique_ptr<Expr> Parser::logicAnd() {
    std::unique_ptr<Expr> expr = bitwiseOr();
    while (match({TokenType::AND})) {
        Token op = previous();
        std::unique_ptr<Expr> right = bitwiseOr();
        expr = std::make_unique<BinaryExpr>(std::move(expr), op, std::move(right));
    }
    return expr;
}

std::unique_ptr<Expr> Parser::bitwiseOr() {
    std::unique_ptr<Expr> expr = bitwiseXor();
    while (match({TokenType::BITWISE_OR})) {
        Token op = previous();
        std::unique_ptr<Expr> right = bitwiseXor();
        expr = std::make_unique<BinaryExpr>(std::move(expr), op, std::move(right));
    }
    return expr;
}

std::unique_ptr<Expr> Parser::bitwiseXor() {
    std::unique_ptr<Expr> expr = bitwiseAnd();
    while (match({TokenType::BITWISE_XOR})) {
        Token op = previous();
        std::unique_ptr<Expr> right = bitwiseAnd();
        expr = std::make_unique<BinaryExpr>(std::move(expr), op, std::move(right));
    }
    return expr;
}

std::unique_ptr<Expr> Parser::bitwiseAnd() {
    std::unique_ptr<Expr> expr = equality();
    while (match({TokenType::BITWISE_AND})) {
        Token op = previous();
        std::unique_ptr<Expr> right = equality();
        expr = std::make_unique<BinaryExpr>(std::move(expr), op, std::move(right));
    }
    return expr;
}

std::unique_ptr<Expr> Parser::equality() {
    std::unique_ptr<Expr> expr = comparison();
    while (match({TokenType::BANG_EQUAL, TokenType::EQUAL_EQUAL})) {
        Token op = previous();
        std::unique_ptr<Expr> right = comparison();
        expr = std::make_unique<BinaryExpr>(std::move(expr), op, std::move(right));
    }
    return expr;
}

std::unique_ptr<Expr> Parser::comparison() {
    std::unique_ptr<Expr> expr = elvis();
    while (match({TokenType::GREATER, TokenType::GREATER_EQUAL, TokenType::LESS, TokenType::LESS_EQUAL})) {
        Token op = previous();
        std::unique_ptr<Expr> right = elvis();
        expr = std::make_unique<BinaryExpr>(std::move(expr), op, std::move(right));
    }
    return expr;
}

// a ?: b  is a when it has a value (unwrapped if it is Some), otherwise b. Binds tighter
// than comparison and looser than arithmetic; b is evaluated only when needed.
std::unique_ptr<Expr> Parser::elvis() {
    std::unique_ptr<Expr> expr = bitwiseShift();
    if (match({TokenType::ELVIS})) {
        Token op = previous();
        std::unique_ptr<Expr> fallback;
        // a ?: return x / throw e / break / continue  leaves instead of giving a value.
        // The jump is carried as the only branch of a subject-less `when`.
        std::unique_ptr<Stmt> jump;
        if (match({TokenType::RETURN})) {
            Token keyword = previous();
            std::unique_ptr<Expr> value;
            if (!check(TokenType::SEMICOLON) && !check(TokenType::RIGHT_PAREN) && !check(TokenType::RIGHT_BRACE) &&
                !check(TokenType::COMMA)) {
                value = expression();
            }
            jump = std::make_unique<ReturnStmt>(keyword, std::move(value));
        } else if (match({TokenType::BREAK})) {
            jump = std::make_unique<BreakStmt>(previous());
        } else if (match({TokenType::CONTINUE})) {
            jump = std::make_unique<ContinueStmt>(previous());
        } else if (checkWord("throw")) {
            Token keyword = advance();
            fallback = std::make_unique<ThrowExpr>(keyword, expression());
        } else {
            fallback = elvis(); // right-associative
        }
        if (jump) {
            std::vector<WhenCase> cases;
            cases.emplace_back(std::vector<std::unique_ptr<Expr>>{}, std::move(jump), true);
            fallback = std::make_unique<WhenExpr>(nullptr, std::move(cases));
        }
        expr = std::make_unique<ElvisExpr>(op, std::move(expr), std::move(fallback));
    }
    return expr;
}

std::unique_ptr<Expr> Parser::bitwiseShift() {
    std::unique_ptr<Expr> expr = term();
    while (match({TokenType::LEFT_SHIFT, TokenType::RIGHT_SHIFT})) {
        Token op = previous();
        std::unique_ptr<Expr> right = term();
        expr = std::make_unique<BinaryExpr>(std::move(expr), op, std::move(right));
    }
    return expr;
}

std::unique_ptr<Expr> Parser::term() {
    std::unique_ptr<Expr> expr = factor();
    while (match({TokenType::MINUS, TokenType::PLUS})) {
        Token op = previous();
        std::unique_ptr<Expr> right = factor();
        expr = std::make_unique<BinaryExpr>(std::move(expr), op, std::move(right));
    }
    return expr;
}

std::unique_ptr<Expr> Parser::factor() {
    std::unique_ptr<Expr> expr = cast();
    while (match({TokenType::SLASH, TokenType::STAR, TokenType::PERCENT})) {
        Token op = previous();
        std::unique_ptr<Expr> right = cast();
        expr = std::make_unique<BinaryExpr>(std::move(expr), op, std::move(right));
    }
    return expr;
}

std::unique_ptr<Expr> Parser::unary() {
    if (match({TokenType::BANG, TokenType::NOT, TokenType::MINUS, TokenType::BITWISE_NOT})) {
        Token op = previous();
        std::unique_ptr<Expr> right = unary();
        return std::make_unique<UnaryExpr>(op, std::move(right));
    }

    if (match({TokenType::AWAIT})) {
        Token keyword = previous();
        std::unique_ptr<Expr> expr = unary();
        return std::make_unique<AwaitExpr>(keyword, std::move(expr));
    }

    return call();
}

std::unique_ptr<Expr> Parser::call() {
    std::unique_ptr<Expr> expr = primary();

    // Handle generic type parameters for constructors like Array<T>()
    // Check if we have an identifier followed by <
    // IMPORTANT: Only treat < as generics if followed by a ( after the closing >
    // This prevents false positive with comparisons like: x < 10
    if (auto* varExpr = dynamic_cast<VariableExpr*>(expr.get())) {
        if (check(TokenType::LESS)) {
            // Look ahead to see if this is actually generics (has matching > followed by ()
            // Save current position
            int savedCurrent = current;

            // Try to find matching >
            advance(); // consume <
            int depth = 1;
            bool foundMatchingBracket = false;
            while (depth > 0 && !isAtEnd()) {
                if (check(TokenType::LESS)) {
                    depth++;
                    advance();
                } else if (check(TokenType::GREATER) || (check(TokenType::RIGHT_SHIFT) && depth >= 2)) {
                    depth -= check(TokenType::RIGHT_SHIFT) ? 2 : 1;
                    advance();
                    if (depth == 0) {
                        foundMatchingBracket = true;
                        break;
                    }
                } else if (check(TokenType::SEMICOLON) || check(TokenType::LEFT_BRACE) || check(TokenType::RIGHT_BRACE)) {
                    break; // not a type argument list
                } else {
                    advance();
                }
            }

            // Check if this looks like a generic constructor call
            // (should have ( after the closing >)
            bool isGenericCall = foundMatchingBracket && check(TokenType::LEFT_PAREN);

            if (!isGenericCall) {
                // Not a generic call, restore position
                // This is likely a comparison operator like x < 10
                current = savedCurrent;
            }
            // If it is a generic call, we've already consumed the tokens, which is what we want
        }
    }



    // Check for Struct Initialization: Name { field: value, ... }
    if (auto* varExpr = dynamic_cast<VariableExpr*>(expr.get())) {
        if (check(TokenType::LEFT_BRACE) && !noStructInit) {
            // Check if it looks like a struct init (identifiers followed by colon)
            // Or just a block? Block is statement, here we are in expression.
            // Map literal starts with {.
            // But Map literal is handled in primary().
            
            // We need to verify if this is a struct init.
            // Lookahead: { identifier :
            int savedCurrent = current;
            advance(); // {
            
            bool isStructInit = false;
            if (check(TokenType::IDENTIFIER)) {
                 advance(); // identifier
                 if (check(TokenType::COLON)) {
                     isStructInit = true;
                 }
            } else if (check(TokenType::RIGHT_BRACE)) {
                // Empty struct init? Name {}
                isStructInit = true;
            }
            
            // Restore
            current = savedCurrent;
            
            if (isStructInit) {
                return finishStructInit(varExpr->name);
            }
        }
    }

    while (true) {
        if (match({TokenType::LEFT_PAREN})) {
            expr = finishCall(std::move(expr));
        } else if (check(TokenType::LESS)) {
            // Could be generic function call like func<Type>(args) or comparison
            // Save position BEFORE consuming < for backtracking
            int savedCurrent = current;
            advance(); // consume <

            // Try to parse as generic type arguments
            std::vector<std::string> typeArgs;
            bool isGenericCall = true;
            pendingTypeClose = 0;

            // Try to parse type arguments
            do {
                try {
                    typeArgs.push_back(parseType());
                } catch (...) {
                    isGenericCall = false;
                    break;
                }
            } while (match({TokenType::COMMA}));

            // Check for closing > and following (
            pendingTypeClose = 0;
            // (parseType may have consumed a trailing '>>'; matchTypeClose accounts for it)
            bool closed = isGenericCall && matchTypeClose();
            if (closed && check(TokenType::LEFT_PAREN)) {
                // It's a generic function call - consume ( and parse as call
                advance(); // consume (
                expr = finishCall(std::move(expr));
                // Store type args in the CallExpr (we'll need to extend CallExpr for this)
                // For now, type args are parsed but not stored - the callee name carries them
            } else if (closed && check(TokenType::LEFT_BRACE) && !noStructInit && looksLikeStructInit() &&
                       structInitName(expr.get(), nullptr)) {
                // Generic struct initialization: Result<string, Error> { value: ..., isOk: true }
                // or module-qualified: io.Result<string, Error> { ... }
                Token nameTok;
                structInitName(expr.get(), &nameTok);
                return finishStructInit(nameTok);
            } else {
                // Not a generic call - backtrack and treat < as comparison
                current = savedCurrent;
                pendingTypeClose = 0;
                // Let the comparison parsing handle this by breaking out
                break;
            }
        } else if (match({TokenType::LEFT_BRACKET})) {
            std::unique_ptr<Expr> index = expression();
            Token bracket = consume(TokenType::RIGHT_BRACKET, "Expect ']' after array index.");
            expr = std::make_unique<IndexExpr>(std::move(expr), std::move(index), bracket);
        } else if (match({TokenType::QUESTION_DOT})) {
            // a?.b and a?.m(x): None when a has no value, otherwise the member of the
            // value (unwrapped if a is Some): the function (it) => it.b applied to it.
            Token op = previous();
            Token name = consumeMemberName("Expect property name after '?.'.");
            Token it{TokenType::IDENTIFIER, "__it", op.line, op.column, op.file};
            Token dot{TokenType::DOT, ".", op.line, op.column, op.file};
            std::unique_ptr<Expr> member = std::make_unique<BinaryExpr>(
                std::make_unique<VariableExpr>(it), dot, std::make_unique<VariableExpr>(name));
            if (match({TokenType::LEFT_PAREN})) {
                member = finishCall(std::move(member));
            }
            std::vector<std::unique_ptr<Stmt>> stmts;
            stmts.push_back(std::make_unique<ReturnStmt>(
                Token{TokenType::RETURN, "return", op.line, op.column, op.file}, std::move(member)));
            expr = std::make_unique<SafeNavExpr>(
                op, std::move(expr),
                std::make_unique<LambdaExpr>(std::vector<Token>{it}, std::make_unique<BlockStmt>(std::move(stmts))));
        } else if (match({TokenType::DOT})) {
             Token dot = previous();
             Token name = consumeMemberName("Expect property name after '.'.");
             // `use math as m;` : m.sqrt is math.sqrt
             if (auto* owner = dynamic_cast<VariableExpr*>(expr.get())) {
                 auto alias = moduleAliases.find(owner->name.lexeme);
                 if (alias != moduleAliases.end()) owner->name.lexeme = alias->second;
             }
             // Transform into property access expr (omitted for brevity, simpler to assume variable expr in this context implies access if not call)
             // But strictly we need a GetExpr. Reusing VariableExpr logic or generic BinaryExpr for dot?
             // Let's cheat and make it a BinaryExpr with DOT op
             // Right side needs to be an Expr.
             expr = std::make_unique<BinaryExpr>(std::move(expr), dot, std::make_unique<VariableExpr>(name));
        } else {
            break;
        }
    }
    return expr;
}



// Lookahead at '{': true for `{ ident :` or `{ }`.
bool Parser::looksLikeStructInit() {
    if (!check(TokenType::LEFT_BRACE)) return false;
    if (peekTypeAt(1) == TokenType::RIGHT_BRACE) return true;
    return peekTypeAt(1) == TokenType::IDENTIFIER && peekTypeAt(2) == TokenType::COLON;
}

// For `Name` or `module.Name`, yields the struct name token (the last segment).
bool Parser::structInitName(Expr* expr, Token* out) {
    if (auto* var = dynamic_cast<VariableExpr*>(expr)) {
        if (out) *out = var->name;
        return true;
    }
    if (auto* bin = dynamic_cast<BinaryExpr*>(expr)) {
        if (bin->op.type == TokenType::DOT && dynamic_cast<VariableExpr*>(bin->left.get())) {
            if (auto* right = dynamic_cast<VariableExpr*>(bin->right.get())) {
                if (out) *out = right->name;
                return true;
            }
        }
    }
    return false;
}

std::unique_ptr<Expr> Parser::finishStructInit(Token name) {
    consume(TokenType::LEFT_BRACE, "Expect '{' after struct name.");
    std::vector<std::pair<std::string, std::unique_ptr<Expr>>> fields;

    bool saved = noStructInit;
    noStructInit = false;
    try {
        if (!check(TokenType::RIGHT_BRACE)) {
            do {
                if (check(TokenType::RIGHT_BRACE)) break; // trailing comma
                Token fieldName = consumeMemberName("Expect field name.");
                consume(TokenType::COLON, "Expect ':' after field name.");
                std::unique_ptr<Expr> value = expression();
                fields.push_back({fieldName.lexeme, std::move(value)});
            } while (match({TokenType::COMMA}));
        }
    } catch (...) {
        noStructInit = saved;
        throw;
    }
    noStructInit = saved;

    consume(TokenType::RIGHT_BRACE, "Expect '}' after struct initialization.");

    return std::make_unique<StructInitExpr>(name, std::move(fields));
}

std::unique_ptr<Expr> Parser::finishCall(std::unique_ptr<Expr> callee) {
    // Inside parentheses a '{' can start a struct initializer again
    bool savedNoStructInit = noStructInit;
    noStructInit = false;
    struct Restore { bool& flag; bool value; ~Restore() { flag = value; } } restore{noStructInit, savedNoStructInit};

    std::vector<std::unique_ptr<Expr>> arguments;
    std::vector<std::string> argNames;
    bool anyNamed = false;
    if (!check(TokenType::RIGHT_PAREN)) {
        do {
            std::string argName;
            if (check(TokenType::IDENTIFIER) && peekTypeAt(1) == TokenType::COLON) {
                // Named argument: greet(name: "B", greeting: "Yo")
                argName = advance().lexeme;
                advance(); // ':'
                anyNamed = true;
                arguments.push_back(expression());
            } else if (match({TokenType::DOT_DOT_DOT})) {
                // Spread: sum(...xs) passes the elements of xs as separate arguments
                Token op = previous();
                arguments.push_back(std::make_unique<UnaryExpr>(op, expression()));
            } else {
                arguments.push_back(expression());
            }
            argNames.push_back(argName);
        } while (match({TokenType::COMMA}));
    }
    Token paren = consume(TokenType::RIGHT_PAREN, "Expect ')' after arguments.");
    auto call = std::make_unique<CallExpr>(std::move(callee), paren, std::move(arguments));
    if (anyNamed) call->argNames = std::move(argNames);
    return call;
}

std::unique_ptr<Expr> Parser::primary() {
    // `Optional` is a type keyword, but `Optional.some(v)` / `Optional.none()` use it as a name
    if (check(TokenType::OPTIONAL) && peekTypeAt(1) == TokenType::DOT) {
        Token name = advance();
        name.type = TokenType::IDENTIFIER;
        return std::make_unique<VariableExpr>(name);
    }
    if (match({TokenType::FALSE})) return std::make_unique<LiteralExpr>("false", TokenType::FALSE);
    if (match({TokenType::TRUE})) return std::make_unique<LiteralExpr>("true", TokenType::TRUE);
    if (match({TokenType::NONE})) return std::make_unique<LiteralExpr>("None", TokenType::NONE);

    if (match({TokenType::NUMBER, TokenType::STRING, TokenType::CHAR})) {
        return std::make_unique<LiteralExpr>(previous().lexeme, previous().type);
    }

    // Handle interpolated strings like "Hello $name" or "Value is ${x + 1}"
    if (match({TokenType::INTERPOLATED_STRING})) {
        return parseInterpolatedString(previous().lexeme);
    }

    // expect <expr> else { ... }
    // `expect` stays an ordinary identifier when used as a name: expect(x), expect.y, expect = ...
    if (checkWord("expect")) {
        TokenType next = peekTypeAt(1);
        bool startsOperand = next == TokenType::IDENTIFIER || next == TokenType::THIS ||
                             next == TokenType::AWAIT || next == TokenType::ASYNC;
        if (startsOperand) {
            Token keyword = advance();
            std::unique_ptr<Expr> value = headExpression();
            consume(TokenType::ELSE, "Expect 'else' after expect expression.");
            // `else (e) { ... }` names the failure: the Err payload, the thrown value, or None
            Token errorName{TokenType::IDENTIFIER, "", keyword.line, keyword.column, keyword.file};
            if (match({TokenType::LEFT_PAREN})) {
                errorName = consume(TokenType::IDENTIFIER, "Expect a name for the failure after 'else ('.");
                consume(TokenType::RIGHT_PAREN, "Expect ')' after the failure name.");
            }
            consume(TokenType::LEFT_BRACE, "Expect '{' after 'else' in expect expression.");
            bool saved = noStructInit;
            noStructInit = false;
            std::unique_ptr<Stmt> elseBlock;
            try {
                elseBlock = block();
            } catch (...) {
                noStructInit = saved;
                throw;
            }
            noStructInit = saved;
            auto expect = std::make_unique<ExpectExpr>(keyword, std::move(value), std::move(elseBlock));
            expect->errorName = errorName;
            return expect;
        }
    }

    if (match({TokenType::IDENTIFIER})) {
        // A name imported with `use math.{sqrt};` stands for math.sqrt
        auto imported = importedNames.find(previous().lexeme);
        if (imported != importedNames.end()) {
            Token name = previous();
            Token module{TokenType::IDENTIFIER, imported->second, name.line, name.column, name.file};
            Token dot{TokenType::DOT, ".", name.line, name.column, name.file};
            return std::make_unique<BinaryExpr>(std::make_unique<VariableExpr>(module), dot,
                                                std::make_unique<VariableExpr>(name));
        }
        return std::make_unique<VariableExpr>(previous());
    }

    if (check(TokenType::SELECT) && peekTypeAt(1) == TokenType::LEFT_PAREN) {
        Token name = advance();
        name.type = TokenType::IDENTIFIER;
        return std::make_unique<VariableExpr>(name);
    }

    // Handle 'this'
    if (match({TokenType::THIS})) {
        return std::make_unique<VariableExpr>(previous());
    }

    // `super(args)` in a constructor and `super.method(args)` in a method
    if (check(TokenType::SUPER)) {
        Token keyword = advance();
        if (!check(TokenType::LEFT_PAREN) && !check(TokenType::DOT)) {
            throw ParseError("Expect '(' or '.' after 'super'. Found: " + peek().lexeme, peek().line, peek().column);
        }
        return std::make_unique<VariableExpr>(keyword);
    }

    // Handle fn-keyword lambdas in expression context:
    //   fn() void { ... }
    //   fn(a: int, b: int) int { return a + b; }
    //   fn(x: int) int => x * 2
    if (match({TokenType::FN})) {
        consume(TokenType::LEFT_PAREN, "Expect '(' after 'fn' in lambda expression.");

        std::vector<Token> params;
        if (!check(TokenType::RIGHT_PAREN)) {
            do {
                Token paramName = consume(TokenType::IDENTIFIER, "Expect parameter name.");
                // Skip optional type annotation (: type)
                if (match({TokenType::COLON})) {
                    parseType(); // consume and discard type for LambdaExpr params
                }
                params.push_back(paramName);
            } while (match({TokenType::COMMA}));
        }
        consume(TokenType::RIGHT_PAREN, "Expect ')' after lambda parameters.");

        // Skip optional return type
        if (!check(TokenType::LEFT_BRACE) && !check(TokenType::ARROW)) {
            if (isTypeStart()) {
                parseType();
            }
        }

        // Parse body: either block { ... } or arrow => expr
        if (match({TokenType::ARROW})) {
            std::unique_ptr<Stmt> body = parseLambdaBody();
            return std::make_unique<LambdaExpr>(std::move(params), std::move(body));
        }

        // Block body
        consume(TokenType::LEFT_BRACE, "Expect '{' or '=>' after fn lambda signature.");
        std::vector<std::unique_ptr<Stmt>> stmts;
        while (!check(TokenType::RIGHT_BRACE) && !isAtEnd()) {
            stmts.push_back(declaration());
        }
        consume(TokenType::RIGHT_BRACE, "Expect '}' after fn lambda body.");
        auto body = std::make_unique<BlockStmt>(std::move(stmts));
        return std::make_unique<LambdaExpr>(std::move(params), std::move(body));
    }

    if (match({TokenType::WHEN})) {
        return whenExpression(); // Parse as expression
    }

    // Allow 'async' as an identifier (for module names like async.delay)
    // OR as async lambda: async () => { ... }
    if (match({TokenType::ASYNC})) {
        // Check if this is an async lambda
        if (check(TokenType::LEFT_PAREN)) {
            advance(); // consume '('

            // Parse async lambda
            // 1. Check for empty lambda: async () =>
            if (check(TokenType::RIGHT_PAREN)) {
                if (current + 1 < tokens.size() && tokens[current + 1].type == TokenType::ARROW) {
                    advance(); // consume )
                    advance(); // consume =>
                    std::unique_ptr<Stmt> body = parseLambdaBody();
                    return std::make_unique<LambdaExpr>(std::vector<Token>{}, std::move(body), true); // isAsync = true
                }
            }

            std::unique_ptr<Expr> expr = expression();

            // 2. Check for multi-param lambda: async (a, b) =>
            if (match({TokenType::COMMA})) {
                std::vector<Token> params;

                // First param
                if (auto* v = dynamic_cast<VariableExpr*>(expr.get())) {
                    params.push_back(v->name);
                } else {
                    throw ParseError("Expect parameter name.", peek().line, peek().column);
                }

                // Remaining params
                do {
                    Token param = consume(TokenType::IDENTIFIER, "Expect parameter name.");
                    params.push_back(param);
                } while (match({TokenType::COMMA}));

                consume(TokenType::RIGHT_PAREN, "Expect ')' after parameters.");
                consume(TokenType::ARROW, "Expect '=>' after lambda parameters.");
                std::unique_ptr<Stmt> body = parseLambdaBody();
                return std::make_unique<LambdaExpr>(std::move(params), std::move(body), true); // isAsync = true
            }

            consume(TokenType::RIGHT_PAREN, "Expect ')' after expression.");

            // 3. Check for single-param lambda: async (a) =>
            if (match({TokenType::ARROW})) {
                std::vector<Token> params;
                if (auto* v = dynamic_cast<VariableExpr*>(expr.get())) {
                    params.push_back(v->name);
                } else {
                    throw ParseError("Expect parameter name.", peek().line, peek().column);
                }
                std::unique_ptr<Stmt> body = parseLambdaBody();
                return std::make_unique<LambdaExpr>(std::move(params), std::move(body), true); // isAsync = true
            }

            // Not a lambda, error - we consumed ASYNC and LEFT_PAREN but it's not a lambda
            throw ParseError("Expected lambda expression after 'async ('.", peek().line, peek().column);
        }

        // Just 'async' as identifier (for async.delay, etc.)
        return std::make_unique<VariableExpr>(previous());
    }

    // Handle If-Expression (Ternary)
    if (match({TokenType::IF})) {
        Token ifKeyword = previous();
        consume(TokenType::LEFT_PAREN, "Expect '(' after 'if'.");
        std::unique_ptr<Expr> condition = expression();
        consume(TokenType::RIGHT_PAREN, "Expect ')' after condition.");
        std::unique_ptr<Expr> thenExpr = expression();
        consume(TokenType::ELSE, "Expect 'else' for if-expression.");
        std::unique_ptr<Expr> elseExpr = expression();
        
        return std::make_unique<IfExpr>(ifKeyword, std::move(condition), std::move(thenExpr), std::move(elseExpr));
    }

    if (match({TokenType::LEFT_PAREN})) {
        // 1. Check for empty lambda: () =>
        if (check(TokenType::RIGHT_PAREN)) {
            // Need to peek next token to see if it is ARROW
            if (current + 1 < tokens.size() && tokens[current + 1].type == TokenType::ARROW) {
                advance(); // consume )
                advance(); // consume =>
                std::unique_ptr<Stmt> body = parseLambdaBody();
                return std::make_unique<LambdaExpr>(std::vector<Token>{}, std::move(body));
            }
        }

        // 1b. Typed parameters: (x: int) => ..., (a: int, b: int) => ...
        if (check(TokenType::IDENTIFIER) && peekTypeAt(1) == TokenType::COLON) {
            std::vector<Token> params;
            do {
                params.push_back(consume(TokenType::IDENTIFIER, "Expect parameter name."));
                if (match({TokenType::COLON})) {
                    parseType(); // lambda parameters are not type-checked
                }
            } while (match({TokenType::COMMA}));
            consume(TokenType::RIGHT_PAREN, "Expect ')' after lambda parameters.");
            // Optional return type: (a: int, b: int) int => a + b
            if (!check(TokenType::ARROW) && isTypeStart()) {
                parseType();
            }
            consume(TokenType::ARROW, "Expect '=>' after lambda parameters.");
            std::unique_ptr<Stmt> body = parseLambdaBody();
            return std::make_unique<LambdaExpr>(std::move(params), std::move(body));
        }

        std::unique_ptr<Expr> expr = expression();

        // 2. Check for multi-param lambda: (a, b) =>
        if (match({TokenType::COMMA})) {
            std::vector<Token> params;
            
            // First param
            if (auto* v = dynamic_cast<VariableExpr*>(expr.get())) {
                params.push_back(v->name);
            } else {
                throw ParseError("Expect parameter name.", peek().line, peek().column);
            }

            // Remaining params (each may carry a type)
            do {
                Token param = consume(TokenType::IDENTIFIER, "Expect parameter name.");
                if (match({TokenType::COLON})) {
                    parseType();
                }
                params.push_back(param);
            } while (match({TokenType::COMMA}));

            consume(TokenType::RIGHT_PAREN, "Expect ')' after parameters.");
            consume(TokenType::ARROW, "Expect '=>' after lambda parameters.");
            std::unique_ptr<Stmt> body = parseLambdaBody();
            return std::make_unique<LambdaExpr>(std::move(params), std::move(body));
        }

        consume(TokenType::RIGHT_PAREN, "Expect ')' after expression.");

        // 3. Check for single-param lambda: (a) =>
        if (match({TokenType::ARROW})) {
            std::vector<Token> params;
            if (auto* v = dynamic_cast<VariableExpr*>(expr.get())) {
                params.push_back(v->name);
            } else {
                throw ParseError("Expect parameter name.", peek().line, peek().column);
            }
            std::unique_ptr<Stmt> body = parseLambdaBody();
            return std::make_unique<LambdaExpr>(std::move(params), std::move(body));
        }

        return std::make_unique<GroupingExpr>(std::move(expr));
    }

    // Handle array literals: [expr, expr, ...]
    if (match({TokenType::LEFT_BRACKET})) {
        std::vector<std::unique_ptr<Expr>> elements;
        if (!check(TokenType::RIGHT_BRACKET)) {
            do {
                elements.push_back(expression());
            } while (match({TokenType::COMMA}));
        }
        consume(TokenType::RIGHT_BRACKET, "Expect ']' after array elements.");
        return std::make_unique<ArrayLiteralExpr>(std::move(elements));
    }

    // Handle map/object literals: { key: value, ... }
    if (match({TokenType::LEFT_BRACE})) {
        std::vector<std::pair<std::string, std::unique_ptr<Expr>>> entries;
        bool intKeys = true;
        if (!check(TokenType::RIGHT_BRACE)) {
            do {
                intKeys = intKeys && check(TokenType::NUMBER);
                // Accept both identifier and string literal as map keys
                std::string keyStr;
                if (check(TokenType::IDENTIFIER)) {
                    Token key = advance();
                    keyStr = key.lexeme;
                } else if (check(TokenType::STRING)) {
                    Token key = advance();
                    keyStr = key.lexeme;
                } else if (check(TokenType::NUMBER) && !isFloatLiteral(peek().lexeme)) {
                    // {1: "one"}: keys are strings; m[1] and m["1"] name the same entry
                    keyStr = std::to_string(parseIntLiteral(advance().lexeme));
                } else {
                    throw ParseError("Expect key (identifier, string or integer) in map literal.", peek().line, peek().column);
                }
                consume(TokenType::COLON, "Expect ':' after key in map literal.");
                std::unique_ptr<Expr> value = expression();
                entries.push_back({keyStr, std::move(value)});
            } while (match({TokenType::COMMA}));
        }
        consume(TokenType::RIGHT_BRACE, "Expect '}' after map literal.");
        auto literal = std::make_unique<MapLiteralExpr>(std::move(entries));
        literal->intKeys = intKeys;
        return literal;
    }

    throw ParseError("Expect expression. Found: " + peek().lexeme, peek().line, peek().column);
}

// New cast() function
std::unique_ptr<Expr> Parser::cast() {
    std::unique_ptr<Expr> expr = unary(); // Start with a unary expression
    if (match({TokenType::AS})) {
        Token asToken = previous(); // The 'as' keyword
        
        // Check for optional '?' for safe cast
        bool isSafe = false;
        if (match({TokenType::QUESTION})) {
            isSafe = true;
        }

        std::string typeName = parseCastType(); // Parse target type without consuming * (ambiguous with multiply)
        
        // Convert typeName string back to TokenType for CastExpr
        TokenType targetTypeToken = TokenType::IDENTIFIER; // Default to IDENTIFIER
        if (typeName == "int") targetTypeToken = TokenType::INT;
        else if (typeName == "double") targetTypeToken = TokenType::DOUBLE;
        else if (typeName == "string") targetTypeToken = TokenType::STRING;
        else if (typeName == "bool") targetTypeToken = TokenType::BOOL;
        else if (typeName == "char") targetTypeToken = TokenType::CHAR;
        else if (typeName == "void") targetTypeToken = TokenType::VOID;
        else if (typeName == "unit") targetTypeToken = TokenType::UNIT;
        else if (typeName.rfind("Optional<", 0) == 0) targetTypeToken = TokenType::OPTIONAL; // Handle Optional<T>
        else {
            // For custom types, IDENTIFIER is fine for now
        }
        
        // Create a CastExpr node
        return std::make_unique<CastExpr>(std::move(expr), Token{targetTypeToken, typeName, asToken.line, asToken.column}, isSafe);
    }
    return expr;
}

// --- Helpers ---

std::string Parser::parseType() {
    if (match({TokenType::OPTIONAL})) {
        consume(TokenType::LESS, "Expect <");
        std::string inner = parseType();
        if (!matchTypeClose()) consume(TokenType::GREATER, "Expect >");
        return "Optional<" + inner + ">";
    }
    // Function types: fn(Context) void, fn(a: int, b: int) int
    if (match({TokenType::FN})) {
        std::string typeName = "fn(";
        consume(TokenType::LEFT_PAREN, "Expect '(' in function type.");
        if (!check(TokenType::RIGHT_PAREN)) {
            bool first = true;
            do {
                // Optional parameter name: `name: Type`
                if (check(TokenType::IDENTIFIER) && peekTypeAt(1) == TokenType::COLON) {
                    advance();
                    advance();
                }
                if (!first) typeName += ", ";
                typeName += parseType();
                first = false;
            } while (match({TokenType::COMMA}));
        }
        consume(TokenType::RIGHT_PAREN, "Expect ')' in function type.");
        typeName += ")";
        if (isTypeStart()) {
            typeName += " " + parseType();
        }
        return typeName;
    }
    // Include ASYNC to support async.Promise<T> type syntax
    if (match({TokenType::IDENTIFIER, TokenType::INT, TokenType::STRING, TokenType::BOOL, TokenType::DOUBLE, TokenType::VOID, TokenType::UNIT,
                TokenType::I8, TokenType::I16, TokenType::I32, TokenType::I64,
                TokenType::U8, TokenType::U16, TokenType::U32, TokenType::U64,
                TokenType::F32, TokenType::F64, TokenType::USIZE, TokenType::ISIZE,
                TokenType::ASYNC})) {
        std::string typeName = previous().lexeme;

        // Handle qualified type names (e.g., io.Error, module.Type)
        while (match({TokenType::DOT})) {
            Token name = consume(TokenType::IDENTIFIER, "Expect type name after '.'");
            typeName += "." + name.lexeme;
        }

        // Handle generic type parameters (e.g., Result<string, Error>, Array<int>)
        if (match({TokenType::LESS})) {
            typeName += "<";
            int depth = 1;
            while (depth > 0 && !isAtEnd()) {
                Token token = advance();
                if (token.type == TokenType::RIGHT_SHIFT) {
                    // `>>` closes two generic levels (Array<Map<string, int>>). If only one
                    // level is open here, the second '>' belongs to the enclosing type list.
                    if (depth >= 2) {
                        typeName += ">>";
                        depth -= 2;
                    } else {
                        typeName += ">";
                        depth -= 1;
                        pendingTypeClose++;
                    }
                    continue;
                }
                typeName += token.lexeme;
                if (token.type == TokenType::LESS) {
                    depth++;
                } else if (token.type == TokenType::GREATER) {
                    depth--;
                }
            }
        }

        // Handle pointer type suffix '*' (e.g., i32*, u8*)
        while (match({TokenType::STAR})) {
            typeName += "*";
        }

        // Handle optional type suffix '?' (e.g., String?)
        if (match({TokenType::QUESTION})) {
             typeName += "?";
        }

        return typeName;
    }
    Token t = peek();
    throw ParseError("Expect type. Found: " + t.lexeme, t.line, t.column);
}

// Like parseType() but does not consume '*' as pointer suffix,
// since in cast context (expr as int * 2), '*' is ambiguous with multiplication.
std::string Parser::parseCastType() {
    if (match({TokenType::OPTIONAL})) {
        consume(TokenType::LESS, "Expect <");
        std::string inner = parseCastType();
        if (!matchTypeClose()) consume(TokenType::GREATER, "Expect >");
        return "Optional<" + inner + ">";
    }
    if (match({TokenType::IDENTIFIER, TokenType::INT, TokenType::STRING, TokenType::BOOL, TokenType::DOUBLE, TokenType::VOID,
                TokenType::I8, TokenType::I16, TokenType::I32, TokenType::I64,
                TokenType::U8, TokenType::U16, TokenType::U32, TokenType::U64,
                TokenType::F32, TokenType::F64, TokenType::USIZE, TokenType::ISIZE,
                TokenType::ASYNC})) {
        std::string typeName = previous().lexeme;

        while (match({TokenType::DOT})) {
            Token name = consume(TokenType::IDENTIFIER, "Expect type name after '.'");
            typeName += "." + name.lexeme;
        }

        if (match({TokenType::LESS})) {
            typeName += "<";
            int depth = 1;
            while (depth > 0 && !isAtEnd()) {
                Token token = advance();
                if (token.type == TokenType::RIGHT_SHIFT) {
                    if (depth >= 2) { typeName += ">>"; depth -= 2; }
                    else { typeName += ">"; depth -= 1; pendingTypeClose++; }
                    continue;
                }
                typeName += token.lexeme;
                if (token.type == TokenType::LESS) depth++;
                else if (token.type == TokenType::GREATER) depth--;
            }
        }

        // No pointer suffix '*' — ambiguous with multiplication in cast context
        // No optional suffix '?' — ambiguous with ternary

        return typeName;
    }
    Token t = peek();
    throw ParseError("Expect type. Found: " + t.lexeme, t.line, t.column);
}

// Consumes the '>' that closes a type-argument list, including the second half of
// a '>>' token already consumed by parseType().
bool Parser::matchTypeClose() {
    if (pendingTypeClose > 0) {
        pendingTypeClose--;
        return true;
    }
    return match({TokenType::GREATER});
}

bool Parser::match(const std::vector<TokenType>& types) {
    for (TokenType type : types) {
        if (check(type)) {
            advance();
            return true;
        }
    }
    return false;
}

bool Parser::check(TokenType type) {
    if (isAtEnd()) return false;
    return peek().type == type;
}

Token Parser::advance() {
    if (!isAtEnd()) current++;
    return previous();
}

bool Parser::isAtEnd() {
    return peek().type == TokenType::END_OF_FILE;
}

Token Parser::peek() {
    return tokens[current];
}

Token Parser::previous() {
    return tokens[current - 1];
}

Token Parser::consume(TokenType type, std::string message) {
    if (check(type)) return advance();
    Token t = peek();
    throw ParseError(message + " Found: " + t.lexeme, t.line, t.column);
}

std::unique_ptr<Stmt> Parser::parseLambdaBody() {
    if (match({TokenType::LEFT_BRACE})) {
        return block();
    } else {
        std::unique_ptr<Expr> expr = expression();
        // Wrap expression in a ReturnStmt for implicit return
        // We wrap that in a BlockStmt to match LambdaExpr signature expectation if needed? 
        // LambdaExpr takes Stmt, so ReturnStmt is fine. But execution of Lambda usually expects a Block.
        // Let's return a Block containing the ReturnStmt.
        std::vector<std::unique_ptr<Stmt>> stmts;
        stmts.push_back(std::make_unique<ReturnStmt>(Token{TokenType::RETURN, "return", 0, 0}, std::move(expr)));
        return std::make_unique<BlockStmt>(std::move(stmts));
    }
}

void Parser::synchronize() {
    advance();
    while (!isAtEnd()) {
        if (previous().type == TokenType::SEMICOLON) return;
        switch (peek().type) {
            case TokenType::CLASS:
            case TokenType::FN:
            case TokenType::VAR:
            case TokenType::VAL:
            case TokenType::FOR:
            case TokenType::IF:
            case TokenType::WHILE:
            case TokenType::RETURN:
                return;
            default: // Ignore
                break;
        }
        advance();
    }
}

// --- Documentation Parsing ---

void Parser::consumeDocComment() {
    // The doc comment in front of the current token, if there is one. A comment that was
    // in front of something else never carries over.
    pendingDocComment.reset();
    auto found = docComments.find(current);
    if (found != docComments.end()) {
        const Token& docToken = found->second;
        pendingDocComment = parseDocComment(docToken.docText);
        pendingDocComment->line = docToken.line;
        pendingDocComment->rawText = docToken.docText;
    }
}

std::unique_ptr<DocComment> Parser::takePendingDoc() {
    return std::move(pendingDocComment);
}

std::unique_ptr<DocComment> Parser::parseDocComment(const std::string& rawText) {
    auto doc = std::make_unique<DocComment>();

    std::istringstream stream(rawText);
    std::string line;
    std::string currentSection;
    bool inDescription = true;
    std::string currentTag;
    std::string currentTagContent;

    while (std::getline(stream, line)) {
        // Trim whitespace
        size_t start = line.find_first_not_of(" \t");
        if (start == std::string::npos) {
            // Empty line
            if (inDescription && !currentSection.empty()) {
                currentSection += "\n\n";
            } else if (!currentTag.empty()) {
                currentTagContent += "\n";
            }
            continue;
        }

        line = line.substr(start);

        // Check for tags
        if (line[0] == '@') {
            // Save previous tag if any
            if (!currentTag.empty()) {
                saveTag(doc, currentTag, currentTagContent);
                currentTag = "";
                currentTagContent = "";
            }

            inDescription = false;

            // Parse tag
            size_t spacePos = line.find(' ');
            std::string tagName = (spacePos != std::string::npos)
                ? line.substr(1, spacePos - 1)
                : line.substr(1);
            std::string tagContent = (spacePos != std::string::npos)
                ? line.substr(spacePos + 1)
                : "";

            currentTag = tagName;
            currentTagContent = tagContent;
        } else {
            // Regular text
            if (inDescription) {
                currentSection += line + " ";
            } else if (!currentTag.empty()) {
                // Continuation of a tag (e.g., multi-line @example)
                if (!currentTagContent.empty()) {
                    currentTagContent += "\n";
                }
                currentTagContent += line;
            }
        }
    }

    // Save last tag if any
    if (!currentTag.empty()) {
        saveTag(doc, currentTag, currentTagContent);
    }

    // Finalize description
    if (!currentSection.empty()) {
        // Split summary from description at first paragraph break
        size_t doubleNewline = currentSection.find("\n\n");
        if (doubleNewline != std::string::npos) {
            doc->summary = currentSection.substr(0, doubleNewline);
            doc->description = currentSection;
        } else {
            doc->summary = currentSection;
            doc->description = currentSection;
        }

        // Trim trailing whitespace
        while (!doc->summary.empty() && std::isspace(doc->summary.back())) {
            doc->summary.pop_back();
        }
    }

    return doc;
}

void Parser::saveTag(std::unique_ptr<DocComment>& doc, const std::string& tagName, const std::string& tagContent) {
    if (tagName == "param") {
        // Format: @param name description
        ParamDoc param;
        std::istringstream paramStream(tagContent);
        paramStream >> param.name;

        // Rest is description
        std::getline(paramStream, param.description);
        if (!param.description.empty() && param.description[0] == ' ') {
            param.description = param.description.substr(1);
        }

        doc->params.push_back(param);
    } else if (tagName == "return" || tagName == "returns") {
        doc->returnDoc = tagContent;
    } else if (tagName == "throws") {
        doc->throws.push_back(tagContent);
    } else if (tagName == "example") {
        doc->examples.push_back(tagContent);
    } else if (tagName == "since") {
        doc->since = tagContent;
    } else if (tagName == "deprecated") {
        doc->deprecated = tagContent;
    } else {
        doc->customTags[tagName] = tagContent;
    }
}

} // namespace stratos