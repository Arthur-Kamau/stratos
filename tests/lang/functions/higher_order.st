package main;

fn apply(f: fn(int) int, x: int) int {
    return f(x);
}

fn applyTwice(f: fn(int) int, x: int) int {
    return f(f(x));
}

fn main() {
    val twice = fn(x: int) int => x * 2;
    println(apply(twice, 4));
    println(applyTwice(twice, 3));
    println(applyTwice(fn(x: int) int => x + 1, 0));
    val t = twice;
    println(t(8));
    val fs = [fn(x: int) int => x + 1, fn(x: int) int => x * 10];
    println(fs[1](4));
    var acc = 1;
    for f in fs {
        acc = f(acc);
    }
    println(acc);
}
