package main;

fn apply(f: fn(int) int, x: int) int {
    return f(x);
}

fn main() {
    println(apply(fn(x: int) int => x + 1, 2));
}
