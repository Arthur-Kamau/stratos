package main;

fn f() {
    defer println("deferred");
    println("body");
}

fn main() {
    f();
}
