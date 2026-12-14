#ifndef STRATOS_TOKEN_H
#define STRATOS_TOKEN_H

#include <string>
#include <iostream>

namespace stratos {

#ifdef _WIN32
// Undefine conflicting macros from windows.h
#undef FALSE
#undef TRUE
#undef ERROR
#undef VOID
#undef INT
#undef DOUBLE
#undef BOOL
#undef THIS
#undef INTERFACE
#undef IGNORE
#undef CONST
#undef STRICT
#undef OPTIONAL
// NONE is usually not defined, but good to be safe if it is.
#undef NONE
#endif

enum class TokenType {
    // Single-character tokens
    LEFT_PAREN, RIGHT_PAREN, LEFT_BRACE, RIGHT_BRACE,
    LEFT_BRACKET, RIGHT_BRACKET,
    COMMA, DOT, MINUS, PLUS, SEMICOLON, SLASH, STAR, PERCENT,
    COLON,

    // One or two character tokens
    BANG, BANG_EQUAL,
    EQUAL, EQUAL_EQUAL,
    GREATER, GREATER_EQUAL,
    LESS, LESS_EQUAL,
    PIPE, // |>
    PLUS_EQUAL, MINUS_EQUAL, STAR_EQUAL, SLASH_EQUAL, PERCENT_EQUAL,
    PLUS_PLUS, MINUS_MINUS, // ++ and -- (statement-only: `i++;`)
    ARROW, // ->
    LEFT_ARROW, // <-
    QUESTION, // ?
    QUESTION_DOT, // ?.
    ELVIS, // ?:
    DOT_DOT, // ..  (exclusive range: 0..3 is 0, 1, 2)
    DOT_DOT_EQUAL, // ..= (inclusive range: 0..=3 is 0, 1, 2, 3)
    DOT_DOT_DOT, // ...

    // Bitwise operators
    BITWISE_AND, // &
    BITWISE_OR,  // |
    BITWISE_XOR, // ^
    BITWISE_NOT, // ~
    LEFT_SHIFT,  // <<
    RIGHT_SHIFT, // >>

    // Literals
    IDENTIFIER, STRING, NUMBER, CHAR,
    INTERPOLATED_STRING, // String with $var or ${expr} interpolation

    // Keywords
    AND, OR, NOT,
    CLASS, STRUCT, INTERFACE, ENUM, PACKAGE, USE, AS,
    BREAK, CONTINUE, DEFER, CASE,
    ELSE, FALSE, FN, FOR, IF, NONE,
    RETURN, SUPER, THIS, TRUE, VAR, VAL,
    WHILE, WHEN, SELECT,
    ASYNC, AWAIT,
    INT, DOUBLE, BOOL, VOID, UNIT, OPTIONAL,
    // Low-level numeric types (like Rust/Zig)
    I8, I16, I32, I64,
    U8, U16, U32, U64,
    F32, F64,
    USIZE, ISIZE,
    CONSTRUCTOR, PUB,
    TYPE, // for type aliases: type Handler = Function<...>

    // Documentation
    DOC_COMMENT,

    // EOF
    END_OF_FILE,
    ERROR
};

struct Token {
    TokenType type;
    std::string lexeme;
    int line;
    int column;
    std::string file;       // Path to the source file
    std::string docText;  // For DOC_COMMENT tokens - stores the raw comment text

    // Helper to print token for debugging
    std::string toString() const {
        return "Token(" + std::to_string(static_cast<int>(type)) + ", '" + lexeme + "', " + file + ":" + std::to_string(line) + ":" + std::to_string(column) + ")";
    }
};

// --- Number literals -------------------------------------------------------
// A NUMBER token keeps the text the user wrote (`0b1010`, `1_000`, `1.5e3`), so tools
// that print tokens back (the formatter) do not rewrite it. Every stage that needs the
// value goes through these helpers, so they agree on what is an int and what is a double.

inline std::string numberLiteralDigits(const std::string& raw) {
    std::string out;
    for (char c : raw) if (c != '_') out += c;
    return out;
}

inline bool numberLiteralHasPrefix(const std::string& text, char lower) {
    return text.size() > 2 && text[0] == '0' && (text[1] == lower || text[1] == lower - 32);
}

// True for `1.5`, `1e3`, `1.5e-3`. Hex digits may contain 'e' and are never floats.
inline bool isFloatLiteral(const std::string& raw) {
    std::string text = numberLiteralDigits(raw);
    if (numberLiteralHasPrefix(text, 'x') || numberLiteralHasPrefix(text, 'b') || numberLiteralHasPrefix(text, 'o')) return false;
    return text.find_first_of(".eE") != std::string::npos;
}

// Value of an integer literal: decimal, 0x hex, 0b binary, 0o octal. A leading zero does
// not mean octal (`010` is ten). Throws std::out_of_range if it does not fit in an int.
inline int parseIntLiteral(const std::string& raw) {
    std::string text = numberLiteralDigits(raw);
    int base = 10;
    if (numberLiteralHasPrefix(text, 'x')) base = 16;
    else if (numberLiteralHasPrefix(text, 'b')) base = 2;
    else if (numberLiteralHasPrefix(text, 'o')) base = 8;
    return std::stoi(base == 10 ? text : text.substr(2), nullptr, base);
}

inline double parseFloatLiteral(const std::string& raw) {
    return std::stod(numberLiteralDigits(raw));
}

} // namespace stratos

#endif // STRATOS_TOKEN_H
