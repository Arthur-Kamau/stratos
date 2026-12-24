package main;

fn main() {
    val n = [1, 2, 3, 4];
    println(n.map(fn(x: int) int => x * x).filter(fn(x: int) bool => x > 1).reduce(fn(a: int, x: int) int => a + x, 0));
    println(["a", "b"].map(fn(s: string) string => s + "!"));
    println(n.filter(fn(x: int) bool => x > 10));
    println(n.map((x) => x + 1));
    println(n.reduce(fn(a: int, x: int) int => a * x, 1));
    println(n);
}
