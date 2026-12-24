#include "stratos/Lexer.h"
#include <iostream>
#include <sstream>

namespace stratos {

std::unordered_map<std::string, TokenType> Lexer::keywords = {
    {"and", TokenType::AND},
    {"class", TokenType::CLASS},
    {"struct", TokenType::STRUCT},
    {"interface", TokenType::INTERFACE},
    {"enum", TokenType::ENUM},
    {"package", TokenType::PACKAGE},
    {"use", TokenType::USE},
    {"as", TokenType::AS}, // Add AS keyword
    {"async", TokenType::ASYNC},
    {"await", TokenType::AWAIT},
    {"break", TokenType::BREAK},
    {"case", TokenType::CASE},
    {"class", TokenType::CLASS},
    {"continue", TokenType::CONTINUE},
    {"defer", TokenType::DEFER},
    {"else", TokenType::ELSE},
    {"false", TokenType::FALSE},
    {"for", TokenType::FOR},
    {"fn", TokenType::FN},
    {"if", TokenType::IF},
    {"None", TokenType::NONE},
    {"or", TokenType::OR},
    {"return", TokenType::RETURN},
    {"super", TokenType::SUPER},
    {"this", TokenType::THIS},
    {"true", TokenType::TRUE},
    {"var", TokenType::VAR},
    {"val", TokenType::VAL},
    {"while", TokenType::WHILE},
    {"when", TokenType::WHEN},
    {"select", TokenType::SELECT},
    {"int", TokenType::INT},
    {"double", TokenType::DOUBLE},
    {"bool", TokenType::BOOL},
    {"void", TokenType::VOID},
    {"unit", TokenType::UNIT},
    {"Optional", TokenType::OPTIONAL},
    // Low-level numeric types (like Rust/Zig)
    {"i8", TokenType::I8},
    {"i16", TokenType::I16},
    {"i32", TokenType::I32},
    {"i64", TokenType::I64},
    {"u8", TokenType::U8},
    {"u16", TokenType::U16},
    {"u32", TokenType::U32},
    {"u64", TokenType::U64},
    {"f32", TokenType::F32},
    {"f64", TokenType::F64},
    {"usize", TokenType::USIZE},
    {"isize", TokenType::ISIZE},
    {"constructor", TokenType::CONSTRUCTOR},
    {"pub", TokenType::PUB},
    {"not", TokenType::NOT},
    {"type", TokenType::TYPE}
};

Lexer::Lexer(const std::string& source, const std::string& source_file) : source(source), source_file(source_file) {}

std::vector<Token> Lexer::scanTokens() {
    while (!isAtEnd()) {
        start = current;
        scanToken();
    }
    tokens.push_back({TokenType::END_OF_FILE, "", line, column, source_file});
    return tokens;
}

bool Lexer::isAtEnd() {
    return current >= source.length();
}

char Lexer::advance() {
    column++;
    return source[current++];
}

void Lexer::addToken(TokenType type) {
    addToken(type, source.substr(start, current - start));
}

void Lexer::addToken(TokenType type, std::string literal) {
    tokens.push_back({type, literal, line, column, source_file});
}

void Lexer::addToken(TokenType type, std::string literal, int startColumn) {
    tokens.push_back({type, literal, line, startColumn, source_file});
}

bool Lexer::match(char expected) {
    if (isAtEnd()) return false;
    if (source[current] != expected) return false;
    current++;
    column++;
    return true;
}

char Lexer::peek() {
    if (isAtEnd()) return '\0';
    return source[current];
}

char Lexer::peekNext() {
    if (current + 1 >= source.length()) return '\0';
    return source[current + 1];
}

void Lexer::scanToken() {
    char c = advance();
    switch (c) {
        case '(': addToken(TokenType::LEFT_PAREN); break;
        case ')': addToken(TokenType::RIGHT_PAREN); break;
        case '{': addToken(TokenType::LEFT_BRACE); break;
        case '}': addToken(TokenType::RIGHT_BRACE); break;
        case '[': addToken(TokenType::LEFT_BRACKET); break;
        case ']': addToken(TokenType::RIGHT_BRACKET); break;
        case ',': addToken(TokenType::COMMA); break;
        case '.': 
            if (match('.')) {
                if (match('.')) addToken(TokenType::DOT_DOT_DOT);
                else if (match('=')) addToken(TokenType::DOT_DOT_EQUAL);
                else addToken(TokenType::DOT_DOT);
            }
            else addToken(TokenType::DOT); 
            break;
        case '-': 
            if (match('=')) addToken(TokenType::MINUS_EQUAL);
            else if (match('>')) addToken(TokenType::ARROW);
            else if (match('-')) addToken(TokenType::MINUS_MINUS);
            else addToken(TokenType::MINUS); 
            break;
        case '+': 
            if (match('=')) addToken(TokenType::PLUS_EQUAL);
            else if (match('+')) addToken(TokenType::PLUS_PLUS);
            else addToken(TokenType::PLUS);
            break;
        case ';': addToken(TokenType::SEMICOLON); break;
        case '*':
            addToken(match('=') ? TokenType::STAR_EQUAL : TokenType::STAR);
            break;
        case '%': addToken(match('=') ? TokenType::PERCENT_EQUAL : TokenType::PERCENT); break;
        case ':': 
            addToken(TokenType::COLON); 
            break;
        case '!':
            addToken(match('=') ? TokenType::BANG_EQUAL : TokenType::BANG);
            break;
        case '=':
            if (match('=')) addToken(TokenType::EQUAL_EQUAL);
            else if (match('>')) addToken(TokenType::ARROW);  // Support => for lambdas
            else addToken(TokenType::EQUAL);
            break;
        case '<':
            if (match('=')) addToken(TokenType::LESS_EQUAL);
            else if (match('<')) addToken(TokenType::LEFT_SHIFT);
            else if (match('-')) addToken(TokenType::LEFT_ARROW);
            else addToken(TokenType::LESS);
            break;
        case '>':
            if (match('=')) addToken(TokenType::GREATER_EQUAL);
            else if (match('>')) addToken(TokenType::RIGHT_SHIFT);
            else addToken(TokenType::GREATER);
            break;
        case '|':
            if (match('>')) addToken(TokenType::PIPE);
            else if (match('|')) addToken(TokenType::OR);
            else addToken(TokenType::BITWISE_OR);
            break;
        case '&':
            if (match('&')) addToken(TokenType::AND);
            else addToken(TokenType::BITWISE_AND);
            break;
        case '^': addToken(TokenType::BITWISE_XOR); break;
        case '~': addToken(TokenType::BITWISE_NOT); break;
        case '?':
             if (match('.')) addToken(TokenType::QUESTION_DOT);
             else if (match(':')) addToken(TokenType::ELVIS);
             else addToken(TokenType::QUESTION);
             break;
        case '/':
            if (match('/')) {
                // `///` (exactly three slashes) is a line of a doc comment: consecutive
                // such lines make one DOC_COMMENT token. Anything else is a comment.
                bool isDocLine = peek() == '/' && peekNext() != '/';
                if (isDocLine) advance();
                int startColumn = column;
                std::string text;
                while (peek() != '\n' && !isAtEnd()) text += advance();
                if (isDocLine) {
                    if (!text.empty() && text.back() == '\r') text.pop_back();
                    if (!text.empty() && text.front() == ' ') text.erase(0, 1);
                    bool continues = !tokens.empty() && tokens.back().type == TokenType::DOC_COMMENT &&
                                     lineDocEndLine == line - 1;
                    if (continues) {
                        tokens.back().docText += "\n" + text;
                        tokens.back().lexeme += "\n///" + text;
                    } else {
                        Token docToken;
                        docToken.type = TokenType::DOC_COMMENT;
                        docToken.lexeme = "///" + text;
                        docToken.docText = text;
                        docToken.line = line;
                        docToken.column = startColumn;
                        docToken.file = source_file;
                        tokens.push_back(docToken);
                    }
                    lineDocEndLine = line;
                }
            } else if (match('*')) {
                // Block comment or doc comment
                blockComment();
            } else if (match('=')) {
                addToken(TokenType::SLASH_EQUAL);
            } else {
                addToken(TokenType::SLASH);
            }
            break;
        case ' ':
        case '\r':
        case '\t':
            // Ignore whitespace
            break;
        case '\n':
            line++;
            column = 0;
            break;
        case '"': string(); break;
        case '\'': character(); break;
        default:
            if (isDigit(c)) {
                number();
            } else if (isAlpha(c)) {
                identifier();
            } else {
                std::cerr << "Unexpected character at line " << line << ": " << c << std::endl;
            }
            break;
    }
}

void Lexer::string() {
    int tokenStartColumn = column;
    std::string value = "";
    bool hasInterpolation = false;

    // """...""" : same escapes and interpolation as a normal string, but it may span
    // lines and contain unescaped double quotes. Ends at the next """.
    bool triple = peek() == '"' && peekNext() == '"';
    if (triple) {
        advance();
        advance();
    }
    auto atClosingQuote = [&]() {
        if (peek() != '"') return false;
        if (!triple) return true;
        return current + 2 < source.length() && source[current + 1] == '"' && source[current + 2] == '"';
    };

    while (!atClosingQuote() && !isAtEnd()) {
        if (peek() == '\\') {
            // Handle escape sequence
            advance(); // consume backslash
            if (isAtEnd()) {
                std::cerr << "Unterminated string at line " << line << std::endl;
                return;
            }
            char escaped = advance();
            switch (escaped) {
                case 'n': value += '\n'; break;
                case 't': value += '\t'; break;
                case 'r': value += '\r'; break;
                case '\\': value += '\\'; break;
                case '"': value += '"'; break;
                case '0': value += '\0'; break;
                case '$': value += '$'; break; // Escape $ to prevent interpolation
                case '\'': value += '\''; break;
                case 'e': value += '\x1b'; break;
                case 'b': value += '\b'; break;
                case 'f': value += '\f'; break;
                case 'x': {
                    // \xHH: one byte
                    int code = 0, digits = 0;
                    while (digits < 2 && std::isxdigit(static_cast<unsigned char>(peek()))) {
                        char digit = advance();
                        code = code * 16 + (std::isdigit(static_cast<unsigned char>(digit)) ? digit - '0'
                                            : std::tolower(static_cast<unsigned char>(digit)) - 'a' + 10);
                        ++digits;
                    }
                    if (digits == 0) {
                        std::cerr << "Invalid \\x escape in string literal at line " << line << std::endl;
                    } else {
                        value += static_cast<char>(code);
                    }
                    break;
                }
                case 'u': {
                    // \uXXXX or \u{X...}: a code point, stored as UTF-8
                    unsigned long code = 0;
                    int digits = 0;
                    bool braced = peek() == '{';
                    if (braced) advance();
                    while (digits < (braced ? 6 : 4) && std::isxdigit(static_cast<unsigned char>(peek()))) {
                        char digit = advance();
                        code = code * 16 + (std::isdigit(static_cast<unsigned char>(digit)) ? digit - '0'
                                            : std::tolower(static_cast<unsigned char>(digit)) - 'a' + 10);
                        ++digits;
                    }
                    if (braced && peek() == '}') advance();
                    if (digits == 0 || code > 0x10FFFF) {
                        std::cerr << "Invalid \\u escape in string literal at line " << line << std::endl;
                    } else if (code < 0x80) {
                        value += static_cast<char>(code);
                    } else if (code < 0x800) {
                        value += static_cast<char>(0xC0 | (code >> 6));
                        value += static_cast<char>(0x80 | (code & 0x3F));
                    } else if (code < 0x10000) {
                        value += static_cast<char>(0xE0 | (code >> 12));
                        value += static_cast<char>(0x80 | ((code >> 6) & 0x3F));
                        value += static_cast<char>(0x80 | (code & 0x3F));
                    } else {
                        value += static_cast<char>(0xF0 | (code >> 18));
                        value += static_cast<char>(0x80 | ((code >> 12) & 0x3F));
                        value += static_cast<char>(0x80 | ((code >> 6) & 0x3F));
                        value += static_cast<char>(0x80 | (code & 0x3F));
                    }
                    break;
                }
                default:
                    std::cerr << "Invalid escape sequence in string literal at line " << line << std::endl;
                    value += escaped; // Include the character anyway
                    break;
            }
        } else if (peek() == '$') {
            // Check for interpolation: $identifier or ${expression}
            char next = peekNext();
            if (isAlpha(next) || next == '_' || next == '{') {
                hasInterpolation = true;
                value += advance(); // Add the $
                if (peek() == '{') {
                    // ${expression} - include everything until }
                    value += advance(); // Add the {
                    int braceCount = 1;
                    while (braceCount > 0 && !isAtEnd()) {
                        if (peek() == '"') {
                            // A string literal nested inside the interpolated expression,
                            // e.g. "count: ${store.get("count")}". Copy it through verbatim
                            // (the expression is lexed again when the interpolation is parsed).
                            value += advance();
                            while (!isAtEnd() && peek() != '"') {
                                if (peek() == '\\' && current + 1 < source.length()) {
                                    value += advance();
                                }
                                if (peek() == '\n') { line++; column = 0; }
                                value += advance();
                            }
                            if (isAtEnd()) break;
                            value += advance(); // closing quote of the nested literal
                            continue;
                        }
                        if (peek() == '{') braceCount++;
                        if (peek() == '}') braceCount--;
                        if (peek() == '\n') { line++; column = 0; }
                        value += advance();
                    }
                } else {
                    // $identifier - include the identifier
                    while ((isAlphaNumeric(peek()) || peek() == '_') && !isAtEnd()) {
                        value += advance();
                    }
                }
            } else {
                value += advance(); // Just a $ with no interpolation
            }
        } else {
            if (peek() == '\n') {
                line++;
                column = 0;
            }
            value += advance();
        }
    }

    if (isAtEnd()) {
        std::cerr << "Unterminated string at line " << line << std::endl;
        return;
    }

    advance(); // The closing "
    if (triple) {
        advance();
        advance();
    }

    if (hasInterpolation) {
        addToken(TokenType::INTERPOLATED_STRING, value, tokenStartColumn);
    } else {
        addToken(TokenType::STRING, value, tokenStartColumn);
    }
}

void Lexer::character() {
    int tokenStartColumn = column;
    // Character literals should contain exactly one character
    if (isAtEnd() || peek() == '\'') {
        std::cerr << "Empty character literal at line " << line << std::endl;
        return;
    }

    // Handle escape sequences
    char charValue;
    if (peek() == '\\') {
        advance(); // consume backslash
        if (isAtEnd()) {
            std::cerr << "Unterminated character literal at line " << line << std::endl;
            return;
        }
        char escaped = advance();
        switch (escaped) {
            case 'n': charValue = '\n'; break;
            case 't': charValue = '\t'; break;
            case 'r': charValue = '\r'; break;
            case '\\': charValue = '\\'; break;
            case '\'': charValue = '\''; break;
            case '0': charValue = '\0'; break;
            default:
                std::cerr << "Invalid escape sequence in character literal at line " << line << std::endl;
                return;
        }
    } else {
        charValue = advance();
    }

    // Expect closing quote
    if (peek() != '\'') {
        std::cerr << "Unterminated character literal at line " << line << std::endl;
        return;
    }

    advance(); // The closing '
    addToken(TokenType::CHAR, std::string(1, charValue), tokenStartColumn);
}

void Lexer::number() {
    int tokenStartColumn = column - 1;

    // The first digit was consumed by scanToken. '_' may separate digits (1_000) but
    // only between two digits, so `1_` and `1__0` stop the literal and fail to parse.
    auto digits = [&](auto isDigitFn) {
        while (isDigitFn(peek()) || (peek() == '_' && isDigitFn(peekNext()))) advance();
    };
    auto isBinDigit = [](char c) { return c == '0' || c == '1'; };
    auto isOctDigit = [](char c) { return c >= '0' && c <= '7'; };
    auto isHex = [this](char c) { return isHexDigit(c); };
    auto isDec = [this](char c) { return isDigit(c); };

    char first = source[current - 1];
    char marker = peek();
    if (first == '0' && (marker == 'x' || marker == 'X') && isHexDigit(peekNext())) {
        advance();
        digits(isHex);
    } else if (first == '0' && (marker == 'b' || marker == 'B') && isBinDigit(peekNext())) {
        advance();
        digits(isBinDigit);
    } else if (first == '0' && (marker == 'o' || marker == 'O') && isOctDigit(peekNext())) {
        advance();
        digits(isOctDigit);
    } else {
        digits(isDec);

        if (peek() == '.' && isDigit(peekNext())) {
            advance(); // Consume .
            digits(isDec);
        }

        // Exponent: 1e3, 1.5E-3. Only when digits follow, so `2.even()` style member
        // access and identifiers starting with 'e' after a number are not swallowed.
        if (peek() == 'e' || peek() == 'E') {
            size_t look = current + 1;
            if (look < source.length() && (source[look] == '+' || source[look] == '-')) look++;
            if (look < source.length() && isDigit(source[look])) {
                while (current < look) advance();
                digits(isDec);
            }
        }
    }

    std::string numText = source.substr(start, current - start);
    addToken(TokenType::NUMBER, numText, tokenStartColumn);
}

void Lexer::identifier() {
    int tokenStartColumn = column;
    while (isAlphaNumeric(peek())) advance();

    std::string text = source.substr(start, current - start);
    TokenType type = TokenType::IDENTIFIER;
    if (keywords.find(text) != keywords.end()) {
        type = keywords[text];
    }
    addToken(type, text, tokenStartColumn);
}

bool Lexer::isAlpha(char c) {
    return (c >= 'a' && c <= 'z') ||
           (c >= 'A' && c <= 'Z') ||
            c == '_';
}

bool Lexer::isAlphaNumeric(char c) {
    return isAlpha(c) || isDigit(c);
}

bool Lexer::isDigit(char c) {
    return c >= '0' && c <= '9';
}

bool Lexer::isHexDigit(char c) {
    return isDigit(c) || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
}

void Lexer::blockComment() {
    // Check if this is a doc comment (starts with /**)
    bool isDocComment = (peek() == '*' && peekNext() != '/');

    if (isDocComment) {
        advance(); // consume second *
    }

    std::string content = "";
    int startLine = line;
    int startColumn = column;

    // Consume comment content
    while (!(peek() == '*' && peekNext() == '/') && !isAtEnd()) {
        if (peek() == '\n') {
            content += peek();
            line++;
            column = 0;
        } else {
            content += peek();
        }
        advance();
    }

    if (isAtEnd()) {
        std::cerr << "Unterminated block comment at line " << startLine << std::endl;
        return;
    }

    advance(); // *
    advance(); // /

    // If doc comment, create token with content
    if (isDocComment) {
        Token docToken;
        docToken.type = TokenType::DOC_COMMENT;
        docToken.lexeme = "/**" + content + "*/";
        docToken.docText = trimDocComment(content);
            docToken.line = startLine;
            docToken.column = startColumn;
            docToken.file = source_file;
            tokens.push_back(docToken);    }
    // Otherwise, regular comment is discarded (current behavior)
}

std::string Lexer::trimDocComment(const std::string& raw) {
    // Remove leading asterisks and whitespace from each line
    std::string result;
    std::istringstream stream(raw);
    std::string line;

    while (std::getline(stream, line)) {
        // Trim leading whitespace and asterisk
        size_t start = line.find_first_not_of(" \t*");
        if (start != std::string::npos) {
            result += line.substr(start) + "\n";
        } else {
            result += "\n";
        }
    }

    // Remove trailing newlines
    while (!result.empty() && (result.back() == '\n' || result.back() == '\r')) {
        result.pop_back();
    }

    return result;
}

} // namespace stratos
