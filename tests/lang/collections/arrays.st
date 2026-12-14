package main;

fn main() {
    val n: array<int> = [1, 2, 3];
    n.push(4);
    println(n.length());
    println(n[0]);
    println(n);
    println(n.map(fn(x: int) int => x * 2));
    println(n.filter(fn(x: int) bool => x > 2));
    println(n.reduce(fn(a: int, x: int) int => a + x, 0));
    println(n.contains(2));
    println(n.pop());
    println(n.length());
}
