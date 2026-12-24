package main;

fn main() {
    val s = "Hello, World";
    println(s.length());
    println(s.toUpper());
    println(s.toLower());
    println(s.contains("World"));
    println(s.contains("world"));
    println(s.startsWith("Hello"));
    println(s.endsWith("World"));
    println(s.indexOf("o"));
    println(s.indexOf("zz"));
    println(s.lastIndexOf("o"));
    println(s.substring(0, 5));
    println(s.substring(7, 12));
    println(s.replace("World", "There"));
    println(s.charAt(1));
    println(s.isEmpty());
    println("".isEmpty());
    println("".length());
    println(s);
}
