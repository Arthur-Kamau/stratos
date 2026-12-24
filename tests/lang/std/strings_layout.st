package main;

use strings;

fn main() {
    println(strings.truncate("hello world", 8, "..."));
    println(strings.removeWhitespace(" a b c "));
    println(strings.wordCount("one two three"));
    println(strings.wordCount(""));
    println(strings.lines("a\nb"));
    println(strings.indent("x", 2));
    println(strings.center("x", 5, "*"));
    println(strings.commonPrefix(["flower", "flow", "flight"]));
}
