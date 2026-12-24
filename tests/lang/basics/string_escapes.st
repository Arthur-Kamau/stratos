package main;

fn main() {
    val esc = "\x1b[0m";
    println(esc.length());
    println(esc.charCodeAt(0));
    println("\x41\x42");
    println("\u0041\u00e9\u{1F600}".length());
    println("caf\u00e9");
    println("it\'s");
    println("\e".charCodeAt(0));
    val s = "ab";
    val joined = s[0] + s[1];
    println(joined);
    println(joined.length());
}
