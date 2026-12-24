// Strings module - String manipulation utilities
// Inspired by Go's strings package and Kotlin's string extensions

package strings;

// ============================================================================
// Native function declarations (implemented in C++)
// ============================================================================

// Basic string operations
fn length(s: string) int;
fn isEmpty(s: string) bool;
fn contains(haystack: string, needle: string) bool;
fn startsWith(s: string, prefix: string) bool;
fn endsWith(s: string, suffix: string) bool;
fn indexOf(s: string, substr: string) int;
fn substring(s: string, start: int, end: int) string;
fn charAt(s: string, index: int) string;

// Case conversion
fn toUpper(s: string) string;
fn toLower(s: string) string;

// String manipulation
fn trim(s: string) string;
fn split(s: string, delimiter: string) Array<string>;
fn replace(s: string, old: string, new: string) string;
fn replaceFirst(s: string, old: string, new: string) string;
fn charCodeAt(s: string, index: int) int;
fn codePointAt(s: string, index: int) int;
fn replaceAll(s: string, old: string, new: string) string;
fn repeat(s: string, count: int) string;

// Conversion
fn toInt(s: string) int;
fn toDouble(s: string) double;
fn toBytes(s: string) Array<byte>;
fn fromBytes(bytes: Array<byte>) string;

// ============================================================================
// Pure Stratos implementations
// ============================================================================

// Check if string contains only digits
fn isDigit(s: string) bool {
    if isEmpty(s) {
        return false;
    }

    val digits = "0123456789";
    for val i in 0..length(s) {
        val char = charAt(s, i);
        if !contains(digits, char) {
            return false;
        }
    }
    return true;
}

// Check if string contains only letters
fn isAlpha(s: string) bool {
    if isEmpty(s) {
        return false;
    }

    val lower = toLower(s);
    val letters = "abcdefghijklmnopqrstuvwxyz";

    for val char in lower {
        if !contains(letters, char) {
            return false;
        }
    }
    return true;
}

// Check if string contains only alphanumeric characters
fn isAlphaNumeric(s: string) bool {
    if isEmpty(s) {
        return false;
    }

    for val char in s {
        if !isAlpha(char) && !isDigit(char) {
            return false;
        }
    }
    return true;
}

// Capitalize first letter
fn capitalize(s: string) string {
    if isEmpty(s) {
        return s;
    }

    val first = toUpper(substring(s, 0, 1));
    val rest = substring(s, 1, length(s));
    return first + rest;
}

// Uncapitalize first letter
fn uncapitalize(s: string) string {
    if isEmpty(s) {
        return s;
    }

    val first = toLower(substring(s, 0, 1));
    val rest = substring(s, 1, length(s));
    return first + rest;
}

// Convert to camelCase
fn toCamelCase(s: string) string {
    val parts = split(s, " ");
    var result = "";

    for val i in 0..parts.length() {
        if i == 0 {
            result = toLower(parts[i]);
        } else {
            result = result + capitalize(parts[i]);
        }
    }

    return result;
}

// Convert to PascalCase
fn toPascalCase(s: string) string {
    val parts = split(s, " ");
    var result = "";

    for val part in parts {
        result = result + capitalize(part);
    }

    return result;
}

// Convert to snake_case
fn toSnakeCase(s: string) string {
    val parts = split(s, " ");
    var result = "";

    for val  i in 0..parts.length() {
        if i == 0 {
            result = toLower(parts[i]);
        } else {
            result = result + "_" + toLower(parts[i]);
        }
    }

    return result;
}

// Convert to kebab-case
fn toKebabCase(s: string) string {
    val parts = split(s, " ");
    var result = "";

    for val i in 0..parts.length() {
        if i == 0 {
            result = toLower(parts[i]);
        } else {
            result = result + "-" + toLower(parts[i]);
        }
    }

    return result;
}

// Truncate string to max length
fn truncate(s: string, maxLength: int, suffix: string) string {
    if length(s) <= maxLength {
        return s;
    }

    val truncated = substring(s, 0, maxLength - length(suffix));
    return truncated + suffix;
}

// Remove all whitespace
fn removeWhitespace(s: string) string {
    return replaceAll(replaceAll(replaceAll(s, " ", ""), "\t", ""), "\n", "");
}

// Word count
fn wordCount(s: string) int {
    val trimmed = trim(s);
    if isEmpty(trimmed) {
        return 0;
    }

    // A word is a run of characters between whitespace; several spaces are one gap
    var count = 0;
    var inWord = false;
    for c in trimmed {
        if c == " " || c == "\t" || c == "\n" || c == "\r" {
            inWord = false;
        } else if !inWord {
            inWord = true;
            count += 1;
        }
    }
    return count;
}

// Lines
fn lines(s: string) Array<string> {
    return split(s, "\n");
}

// Indent each line
fn indent(s: string, spaces: int) string {
    val padding = repeat(" ", spaces);
    val lineArray = lines(s);
    var result = "";

    for val i in 0..lineArray.length() {
        if i > 0 {
            result = result + "\n";
        }
        result = result + padding + lineArray[i];
    }

    return result;
}

// Center string within width
fn center(s: string, width: int, fill: string) string {
    val len = length(s);
    if len >= width {
        return s;
    }

    val padding = width - len;
    val leftPad = padding / 2;
    val rightPad = padding - leftPad;

    return repeat(fill, leftPad) + s + repeat(fill, rightPad);
}

// Common prefix of strings
fn commonPrefix(strings_array: Array<string>) string {
    if strings_array.length() == 0 {
        return "";
    }

    val first = strings_array[0];
    var prefix = "";

    for val i in 0..length(first) {
        val char = charAt(first, i);
        var match = true;

        for val str in strings_array {
            if match {
                if !startsWith(str, prefix + char) {
                    match = false;
                }
            }
        }

        if match {
            prefix = prefix + char;
        } else {
            break;
        }
    }

    return prefix;
}

// sprintf - String formatting with placeholders
// Supports both {} and Rust-like format specifiers:
//   {} - default formatting (converts to string)
//   %v - value (default formatting)
//   %s - string
//   %d - integer
//   %f - float/double
//   %#v - debug representation (with type info)
// Example: sprintf("Hello %s, you are %d years old", ["Alice", "25"])
// Example: sprintf("Debug: %#v", [someValue])
fn sprintf(format: string, args: Array<string>) string {
    var result = format;

    // Process each argument
    for val i in 0..args.length() {
        val arg = args[i];
        var replaced = false;

        // Try to find format specifiers in order of priority
        // First try %#v (debug format)
        var idx = indexOf(result, "%#v");
        if idx >= 0 {
            val before = substring(result, 0, idx);
            val after = substring(result, idx + 3, length(result));
            result = before + arg + after;
            replaced = true;
        }

        // Then try %v, %s, %d, %f
        if !replaced {
            idx = indexOf(result, "%v");
            if idx < 0 {
                idx = indexOf(result, "%s");
            }
            if idx < 0 {
                idx = indexOf(result, "%d");
            }
            if idx < 0 {
                idx = indexOf(result, "%f");
            }

            if idx >= 0 {
                val before = substring(result, 0, idx);
                val after = substring(result, idx + 2, length(result));
                result = before + arg + after;
                replaced = true;
            }
        }

        // Finally try {} (positional)
        if !replaced {
            idx = indexOf(result, "{}");
            if idx >= 0 {
                val before = substring(result, 0, idx);
                val after = substring(result, idx + 2, length(result));
                result = before + arg + after;
            }
        }
    }

    return result;
}

// More functions implemented natively
fn join(parts: Array<string>, separator: string) string;
fn count(s: string, substr: string) int;                 // occurrences of substr
fn lastIndexOf(s: string, substr: string) int;
fn get(s: string, index: int) string;                    // the character at index, as charAt
fn compare(a: string, b: string) int;                    // negative, 0 or positive
fn equals(a: string, b: string) bool;
fn equalsIgnoreCase(a: string, b: string) bool;
fn isBlank(s: string) bool;                              // empty or only whitespace
fn reverse(s: string) string;
fn toTitle(s: string) string;
fn toString(s: string) string;
fn padLeft(s: string, length: int, pad: string) string;
fn padRight(s: string, length: int, pad: string) string;
fn trimLeft(s: string) string;
fn trimRight(s: string) string;
fn trimPrefix(s: string, prefix: string) string;
fn trimSuffix(s: string, suffix: string) string;
