package main;

fn greet(name: string, greeting: string = "Hi", punct: string = "!") string {
    return "${greeting} ${name}${punct}";
}

fn inc(n: int, by: int = 1) int => n + by;

fn main() {
    println(greet("A"));
    println(greet("A", "Yo"));
    println(greet("A", "Yo", "?"));
    println(inc(5));
    println(inc(5, 10));
}
