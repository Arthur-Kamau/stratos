package main;

fn apply(f: fn(int) int, x: int) int {
    return f(x);
}

fn twice(x: int) int {
    return x * 2;
}

fn main() {
    println(apply(twice, 4));
    val t = twice;
    println(t(8));
    println([1, 2].map(twice));
}
