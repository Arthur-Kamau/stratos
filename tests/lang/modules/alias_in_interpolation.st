package main;

use strings as text;
use math as m;

// A module alias holds inside ${...} as it does outside
fn main() {
    println(text.toUpper("a"));
    println("${text.toUpper("b")}");
    println("max ${m.max(2, 5)} and ${text.repeat("ab", 2)}!");
    val nested = "outer ${"inner ${text.toLower("C")}"}";
    println(nested);
}
