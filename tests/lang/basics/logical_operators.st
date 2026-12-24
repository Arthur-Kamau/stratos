package main;

fn main() {
    println(true && true);
    println(true && false);
    println(false || true);
    println(false || false);
    println(!false);
    println(!!true);
    println(true || false && false);
    println((true || false) && false);
    println(!true || true);
    println(not false && true);
    println(1 < 2 && 2 < 3);
    println(1 > 2 || 2 > 3);
}
