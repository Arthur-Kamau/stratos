package main;

fn change(n: int) {
    n = 99;
}

fn shadow(x: int) int {
    val y = x * 2;
    return y;
}

fn main() {
    var x = 1;
    change(x);
    println(x);
    println(shadow(4));
    println(x);
}
