package main;

use strings;

fn main() {
    val s = "Hello";
    println(s.length());
    println(s.toUpper());
    println(strings.toUpper(s));
    println(s[0]);
    println(s.contains("ell"));
    println("a,b".split(","));
}
