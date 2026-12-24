#include "stratos/Formatter.h"

#include <algorithm>
#include <cctype>
#include <unordered_set>

namespace stratos {

namespace {

const int kIndentWidth = 4;

bool isWordStart(char c) {
    return std::isalpha(static_cast<unsigned char>(c)) || c == '_';
}

bool isWordChar(char c) {
    return std::isalnum(static_cast<unsigned char>(c)) || c == '_';
}

bool isDigit(char c) {
    return c >= '0' && c <= '9';
}

// End of the string literal that starts at `i` (a `"`), following the lexer: escapes,
// `${...}` with nested literals, and """...""" which may span lines.
size_t endOfString(const std::string& s, size_t i) {
    size_t n = s.size();
    bool triple = i + 2 < n && s[i + 1] == '"' && s[i + 2] == '"';
    size_t p = i + (triple ? 3 : 1);
    auto atClose = [&]() {
        if (s[p] != '"') return false;
        if (!triple) return true;
        return p + 2 < n && s[p + 1] == '"' && s[p + 2] == '"';
    };
    while (p < n && !atClose()) {
        if (s[p] == '\\') {
            p += 2;
        } else if (s[p] == '$' && p + 1 < n && s[p + 1] == '{') {
            p += 2;
            int depth = 1;
            while (p < n && depth > 0) {
                if (s[p] == '"') {
                    p++;
                    while (p < n && s[p] != '"') {
                        if (s[p] == '\\' && p + 1 < n) p++;
                        p++;
                    }
                    if (p >= n) break;
                    p++;
                    continue;
                }
                if (s[p] == '{') depth++;
                if (s[p] == '}') depth--;
                p++;
            }
        } else {
            p++;
        }
    }
    if (p >= n) return n;
    return p + (triple ? 3 : 1);
}

// End of the number that starts at `i`, following the lexer.
size_t endOfNumber(const std::string& s, size_t i) {
    size_t n = s.size();
    size_t p = i + 1;
    auto at = [&](size_t k) { return k < n ? s[k] : '\0'; };
    auto digits = [&](auto ok) {
        while (ok(at(p)) || (at(p) == '_' && ok(at(p + 1)))) p++;
    };
    auto hex = [](char c) { return std::isxdigit(static_cast<unsigned char>(c)) != 0; };
    auto bin = [](char c) { return c == '0' || c == '1'; };
    auto oct = [](char c) { return c >= '0' && c <= '7'; };
    char marker = at(p);
    if (s[i] == '0' && (marker == 'x' || marker == 'X') && hex(at(p + 1))) {
        p++;
        digits(hex);
    } else if (s[i] == '0' && (marker == 'b' || marker == 'B') && bin(at(p + 1))) {
        p++;
        digits(bin);
    } else if (s[i] == '0' && (marker == 'o' || marker == 'O') && oct(at(p + 1))) {
        p++;
        digits(oct);
    } else {
        digits(isDigit);
        if (at(p) == '.' && isDigit(at(p + 1))) {
            p++;
            digits(isDigit);
        }
        if (at(p) == 'e' || at(p) == 'E') {
            size_t look = p + 1;
            if (at(look) == '+' || at(look) == '-') look++;
            if (isDigit(at(look))) {
                p = look;
                digits(isDigit);
            }
        }
    }
    return p;
}

// The operators of the lexer, longest first.
const char* const kOperators[] = {"...", "..=", "..", "->", "=>", "==", "!=", "<=", ">=", "<<", ">>", "<-",
                                  "&&", "||", "|>", "?.", "?:", "+=", "-=", "*=", "/=", "%=", "++", "--"};

bool isOneOf(const std::string& text, std::initializer_list<const char*> options) {
    for (const char* option : options) {
        if (text == option) return true;
    }
    return false;
}

std::string rightTrimmed(const std::string& text) {
    size_t end = text.size();
    while (end > 0 && (text[end - 1] == ' ' || text[end - 1] == '\t' || text[end - 1] == '\r')) end--;
    return text.substr(0, end);
}

} // namespace

std::vector<Formatter::Piece> Formatter::scan(const std::string& s) {
    std::vector<Piece> pieces;
    size_t n = s.size();
    size_t i = 0;
    bool space = false;
    int newlines = 0;
    int lineLead = 0;      // width of the white space that leads the current line
    bool leading = true;   // still in that white space
    auto add = [&](Kind kind, size_t end) {
        Piece piece;
        piece.kind = kind;
        piece.text = s.substr(i, end - i);
        piece.spaceBefore = space && newlines == 0;
        piece.newlinesBefore = newlines;
        piece.column = lineLead;
        pieces.push_back(std::move(piece));
        // A piece that spans lines (a block comment, a """ string) ends on a later line
        size_t lastBreak = pieces.back().text.rfind('\n');
        if (lastBreak != std::string::npos) lineLead = 0;
        i = end;
        space = false;
        newlines = 0;
        leading = false;
    };
    while (i < n) {
        char c = s[i];
        if (c == '\n') {
            newlines++;
            lineLead = 0;
            leading = true;
            i++;
        } else if (c == ' ' || c == '\t' || c == '\r') {
            space = true;
            if (leading && c != '\r') lineLead += c == '\t' ? kIndentWidth : 1;
            i++;
        } else if (c == '/' && i + 1 < n && s[i + 1] == '/') {
            size_t end = s.find('\n', i);
            if (end == std::string::npos) end = n;
            add(Kind::LineComment, end);
            pieces.back().text = rightTrimmed(pieces.back().text);
        } else if (c == '/' && i + 1 < n && s[i + 1] == '*') {
            size_t end = s.find("*/", i + 2);
            add(Kind::BlockComment, end == std::string::npos ? n : end + 2);
        } else if (c == '"') {
            add(Kind::String, endOfString(s, i));
        } else if (c == '\'') {
            // 'x' or '\n'; anything else is left to the parser to reject
            size_t end = i + 1;
            if (end < n && s[end] == '\\') end++;
            if (end < n) end++;
            if (end < n && s[end] == '\'') end++;
            add(Kind::Char, end);
        } else if (isDigit(c)) {
            add(Kind::Number, endOfNumber(s, i));
        } else if (isWordStart(c)) {
            size_t end = i + 1;
            while (end < n && isWordChar(s[end])) end++;
            add(Kind::Word, end);
        } else {
            size_t length = 1;
            for (const char* op : kOperators) {
                size_t opLength = std::char_traits<char>::length(op);
                if (s.compare(i, opLength, op) == 0) {
                    length = opLength;
                    break;
                }
            }
            add(Kind::Punct, i + length);
        }
    }
    return pieces;
}

// Keywords after which an expression starts: `return -1`, `if (x)`, `in [1, 2]`.
bool Formatter::isControlKeyword(const std::string& word) {
    static const std::unordered_set<std::string> words = {
        "return", "if", "else", "while", "for", "in", "when", "case", "throw", "await",
        "is", "as", "and", "or", "not", "catch", "yield"};
    return words.count(word) > 0;
}

// True if an expression can end with this piece (so a following `-` is a subtraction
// and a following `(` a call).
bool Formatter::endsOperand(const Piece& piece) {
    switch (piece.kind) {
        case Kind::Word: return !isControlKeyword(piece.text);
        case Kind::Number:
        case Kind::String:
        case Kind::Char: return true;
        case Kind::Punct: return isOneOf(piece.text, {")", "]", "}"});
        default: return false;
    }
}

// The style's answer for the gap before pieces[next] (both pieces are on one line).
bool Formatter::wantsSpace(const std::vector<Piece>& pieces, size_t next) {
    const Piece& p = pieces[next - 1];
    const Piece& n = pieces[next];
    const bool kept = n.spaceBefore;
    const bool pPunct = p.kind == Kind::Punct;
    const bool nPunct = n.kind == Kind::Punct;
    auto isAtom = [](const Piece& piece) {
        return piece.kind == Kind::Word || piece.kind == Kind::Number || piece.kind == Kind::String ||
               piece.kind == Kind::Char;
    };

    if (n.kind == Kind::LineComment || n.kind == Kind::BlockComment) return true;
    if (p.kind == Kind::BlockComment) return kept;

    if (nPunct && isOneOf(n.text, {",", ";"})) return false;
    if (nPunct && isOneOf(n.text, {")", "]"})) return false;
    if (pPunct && isOneOf(p.text, {"(", "["})) return false;

    // Member access and ranges
    if (nPunct && isOneOf(n.text, {".", "?."})) {
        if (p.kind == Kind::Number) return kept;
        return endsOperand(p) ? false : kept;
    }
    if (pPunct && isOneOf(p.text, {".", "?."})) {
        return n.kind == Kind::Word ? false : kept;
    }
    if (nPunct && isOneOf(n.text, {"..", "..="})) return endsOperand(p) ? false : kept;
    if (pPunct && isOneOf(p.text, {"..", "..="})) {
        return (isAtom(n) || (nPunct && n.text == "(")) ? false : kept;
    }

    if (pPunct && isOneOf(p.text, {",", ";"})) return true;

    // Braces: `{}` when empty; otherwise the inside is the author's choice, since
    // `{ return 1; }` and `{"a": 1}` are both usual
    if (pPunct && p.text == "{") return (nPunct && n.text == "}") ? false : kept;
    if (nPunct && n.text == "}") return kept;
    if (nPunct && n.text == "{") return true;
    if (pPunct && p.text == "}" && isAtom(n)) return true;
    if (pPunct && isOneOf(p.text, {")", "]"}) && isAtom(n)) return true;

    // Calls and indexing
    if (nPunct && n.text == "(") {
        if (p.kind == Kind::Word) return isControlKeyword(p.text);
        if (pPunct && isOneOf(p.text, {")", "]"})) return false;
    }
    if (nPunct && n.text == "[") {
        if (p.kind == Kind::Word) return isControlKeyword(p.text);
        if (pPunct && isOneOf(p.text, {")", "]"})) return false;
    }

    // Operators that are always binary
    auto alwaysBinary = [](const Piece& piece) {
        return piece.kind == Kind::Punct &&
               isOneOf(piece.text, {"=", "==", "!=", "<=", ">=", "&&", "||", "+=", "-=", "*=", "/=", "%=",
                                    "=>", "->", "?:", "|>", "+", "/", "%"});
    };
    if (alwaysBinary(n) || alwaysBinary(p)) return true;

    // `-` is a subtraction after an operand and a sign otherwise
    if (nPunct && n.text == "-") return endsOperand(p) ? true : kept;
    if (pPunct && p.text == "-") {
        bool binary = next >= 2 && pieces[next - 1].newlinesBefore == 0 && endsOperand(pieces[next - 2]);
        return binary;
    }

    // `*` between two operands is a multiplication (in `int*` it is part of a type)
    auto startsOperand = [&](const Piece& piece) {
        return isAtom(piece) || (piece.kind == Kind::Punct && isOneOf(piece.text, {"(", "-", "!", "["}));
    };
    if (nPunct && n.text == "*") {
        bool binary = endsOperand(p) && next + 1 < pieces.size() && pieces[next + 1].newlinesBefore == 0 &&
                      startsOperand(pieces[next + 1]);
        return binary ? true : kept;
    }
    if (pPunct && p.text == "*") {
        bool binary = next >= 2 && p.newlinesBefore == 0 && endsOperand(pieces[next - 2]) && startsOperand(n);
        return binary ? true : kept;
    }

    // `x: int`, `"key": value`, `class A : B` (the side before the colon is kept)
    if (pPunct && p.text == ":" && !(nPunct && n.text == ":")) return true;

    if (isAtom(p) && isAtom(n)) return true;
    return kept;
}

// As wantsSpace, but never joins two pieces whose text would then read as something
// else (`- -x` must not become `--x`, `? .` not `?.`).
bool Formatter::spaceBetween(const std::vector<Piece>& pieces, size_t next) {
    if (wantsSpace(pieces, next)) return true;
    const Piece& p = pieces[next - 1];
    const Piece& n = pieces[next];
    if (!n.spaceBefore) return false; // they were already adjacent in the source
    std::vector<Piece> joined = scan(p.text + n.text);
    bool same = joined.size() == 2 && joined[0].text == p.text && joined[1].text == n.text &&
                joined[0].kind == p.kind && joined[1].kind == n.kind;
    return !same;
}

std::string Formatter::format(const std::string& source) {
    std::vector<Piece> pieces = scan(source);
    std::string out;
    if (pieces.empty()) return out;

    struct Open {
        int lineIndent;        // indentation of the line the bracket was opened on
        bool caseBody = false; // inside `{`: the lines after a `case x:` line belong to it
    };
    std::vector<Open> open;
    bool previousLineContinues = false; // the line before ended in an operator

    auto isOpener = [](const Piece& piece) {
        return piece.kind == Kind::Punct && isOneOf(piece.text, {"{", "(", "["});
    };
    auto isCloser = [](const Piece& piece) {
        return piece.kind == Kind::Punct && isOneOf(piece.text, {"}", ")", "]"});
    };
    auto isComment = [](const Piece& piece) {
        return piece.kind == Kind::LineComment || piece.kind == Kind::BlockComment;
    };
    auto endsInOperator = [](const Piece& piece) {
        return piece.kind == Kind::Punct &&
               isOneOf(piece.text, {"=", "==", "!=", "<=", ">=", "&&", "||", "+=", "-=", "*=", "/=", "%=",
                                    "=>", "?:", "|>", "+", "-", "*", "/", "%", "<", ">"});
    };
    auto startsContinuation = [](const Piece& piece) {
        return piece.kind == Kind::Punct &&
               isOneOf(piece.text, {".", "?.", "&&", "||", "?:", "|>", "+", "/", "%", "==", "!=", "="});
    };

    size_t i = 0;
    bool firstLine = true;
    while (i < pieces.size()) {
        // One line of the source: pieces[i .. end)
        size_t end = i + 1;
        while (end < pieces.size() && pieces[end].newlinesBefore == 0) end++;

        // The last piece that is not a comment, and whether the line is a `case x:` label
        size_t lastCode = end;
        for (size_t k = end; k > i; --k) {
            if (!isComment(pieces[k - 1])) {
                lastCode = k - 1;
                break;
            }
        }
        const Piece& first = pieces[i];
        bool hasCode = lastCode != end;
        bool endsWithColon = hasCode && pieces[lastCode].kind == Kind::Punct && pieces[lastCode].text == ":";
        bool caseLabel = first.kind == Kind::Word && endsWithColon &&
                         (first.text == "case" || first.text == "default" || first.text == "else");
        bool caseStart = first.kind == Kind::Word && first.text == "case";

        // Indentation
        int indent;
        size_t leadingClosers = 0;
        while (i + leadingClosers < end && isCloser(pieces[i + leadingClosers])) leadingClosers++;
        if (leadingClosers > 0) {
            size_t depthAfter = open.size() > leadingClosers ? open.size() - leadingClosers : 0;
            indent = depthAfter < open.size() ? open[depthAfter].lineIndent : 0;
        } else {
            indent = open.empty() ? 0 : open.back().lineIndent + 1;
            if (!open.empty() && open.back().caseBody && !caseLabel && !caseStart) indent++;
            if (hasCode && (startsContinuation(first) || previousLineContinues)) indent++;
        }

        // Blank lines: at most one, none at the start of the file
        if (!firstLine) {
            out += '\n';
            if (first.newlinesBefore > 1) out += '\n';
        }
        firstLine = false;
        out.append(static_cast<size_t>(indent) * kIndentWidth, ' ');

        for (size_t k = i; k < end; ++k) {
            const Piece& piece = pieces[k];
            if (k > i && spaceBetween(pieces, k)) out += ' ';
            if (piece.kind == Kind::BlockComment && piece.text.find('\n') != std::string::npos) {
                // The comment moves as a block: its later lines shift by as much as the
                // line it starts on did
                int shift = indent * kIndentWidth - piece.column;
                size_t lineStart = 0;
                bool firstCommentLine = true;
                while (lineStart <= piece.text.size()) {
                    size_t lineEnd = piece.text.find('\n', lineStart);
                    if (lineEnd == std::string::npos) lineEnd = piece.text.size();
                    std::string line = piece.text.substr(lineStart, lineEnd - lineStart);
                    if (firstCommentLine) {
                        out += rightTrimmed(line);
                    } else {
                        int width = 0;
                        size_t content = 0;
                        while (content < line.size() && (line[content] == ' ' || line[content] == '\t')) {
                            width += line[content] == '\t' ? kIndentWidth : 1;
                            content++;
                        }
                        std::string rest = rightTrimmed(line.substr(content));
                        out += '\n';
                        if (!rest.empty()) {
                            out.append(static_cast<size_t>(std::max(0, width + (k == i ? shift : 0))), ' ');
                            out += rest;
                        }
                    }
                    firstCommentLine = false;
                    if (lineEnd == piece.text.size()) break;
                    lineStart = lineEnd + 1;
                }
            } else {
                out += piece.text;
            }

            // Brackets
            if (isOpener(piece)) {
                open.push_back({indent, false});
            } else if (isCloser(piece) && !open.empty()) {
                open.pop_back();
            }
        }

        if (hasCode) {
            if (!open.empty() && pieces[lastCode].kind == Kind::Punct && pieces[lastCode].text != "{" &&
                (caseLabel || caseStart)) {
                open.back().caseBody = caseLabel;
            }
            previousLineContinues = endsInOperator(pieces[lastCode]);
        }
        i = end;
    }
    out += '\n';
    return out;
}

} // namespace stratos
