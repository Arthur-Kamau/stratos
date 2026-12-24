package main;

fn f() {
    for i in 0..2 {
        defer println("deferred");
    }
    println("body");
}

fn main() {
    f();
    println("end");
}
