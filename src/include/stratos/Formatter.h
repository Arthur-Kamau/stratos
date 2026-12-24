#ifndef STRATOS_FORMATTER_H
#define STRATOS_FORMATTER_H

#include <string>
#include <vector>

namespace stratos {

/**
 * Formats Stratos source code.
 *
 * The formatter works on the source text, not on the AST: the parser lowers several
 * constructs (`?:`, `?.`, ranges, `throw`, string interpolation) and drops comments, so
 * a printer of the AST cannot reproduce a program. Working on the text keeps every token
 * and every comment by construction; only white space changes.
 *
 * What it does:
 * - 4 spaces of indentation per open `{`, `(` or `[` (no tabs); bodies of `case x:` and
 *   continuation lines (a line starting with `.`, or following a line that ends in an
 *   operator) are indented one level more
 * - one space around `=`, `==`, `+`, `&&`, `->`, `=>`, `?:` and the like, after `,`, `;`
 *   and `:`, before `{`, and after keywords such as `if` and `while`
 * - no space inside `(...)` and `[...]`, before `,` and `;`, around `.` and `..`, or
 *   between a function name and `(`
 * - where a symbol has more than one meaning (`<`, `>`, `*`, `&`, `?`, `!`), the spacing
 *   in the source is kept
 * - line breaks are kept; runs of blank lines become one; trailing white space goes;
 *   the file ends with one newline
 * - string literals and comments are copied as they are (a block comment that spans
 *   lines moves with the line it starts on)
 *
 * Formatting is idempotent: format(format(x)) == format(x).
 */
class Formatter {
public:
    std::string format(const std::string& source);

private:
    enum class Kind { Word, Number, String, Char, LineComment, BlockComment, Punct };

    struct Piece {
        Kind kind;
        std::string text;
        bool spaceBefore = false;   // white space before it on the same line
        int newlinesBefore = 0;     // line breaks between the previous piece and this one
        int column = 0;             // width of the white space that led its line in the source
    };

    static std::vector<Piece> scan(const std::string& source);
    static bool isControlKeyword(const std::string& word);
    static bool endsOperand(const Piece& piece);
    static bool wantsSpace(const std::vector<Piece>& pieces, size_t next);
    static bool spaceBetween(const std::vector<Piece>& pieces, size_t next);
};

} // namespace stratos

#endif // STRATOS_FORMATTER_H
