package main;

fn main() {
    println("  pad  ".trim() + "|");
    println("ab".repeat(3));
    println("abc".reverse());
    println("a-b-c".split("-"));
    println("a-b-c".split("-").length());
    println("a-b-c".split("-").join("+"));
    println("a-b-c".replaceAll("-", ""));
    println("Hello".toUpper().toLower().length());
    println("abc"[1]);
}
