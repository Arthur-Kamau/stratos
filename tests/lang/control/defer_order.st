package main;

fn f() int {
    defer println("first registered");
    defer println("second registered");
    println("body");
    return 1;
}

fn main() {
    println(f());
}
