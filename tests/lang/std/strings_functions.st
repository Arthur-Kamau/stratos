package main;

use strings;

fn main() {
    println(strings.length("abc"));
    println(strings.isEmpty(""));
    println(strings.isEmpty("a"));
    println(strings.contains("hello", "ell"));
    println(strings.startsWith("hello", "he"));
    println(strings.endsWith("hello", "lo"));
    println(strings.indexOf("hello", "l"));
    println(strings.substring("hello", 1, 3));
    println(strings.charAt("hello", 1));
    println(strings.toLower("ABC"));
    println(strings.trim("  x  ") + "|");
    println(strings.split("a,b,c", ","));
    println(strings.replaceAll("a-b-c", "-", "+"));
    println(strings.repeat("ab", 2));
}
