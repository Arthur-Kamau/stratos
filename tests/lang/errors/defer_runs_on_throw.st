package main;

fn f() {
    defer println("deferred");
    throw "boom";
}

fn main() {
    try {
        f();
    } catch (e) {
        println("caught");
    }
}
