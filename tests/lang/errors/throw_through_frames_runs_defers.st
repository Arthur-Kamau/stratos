package main;

fn inner() {
    defer println("inner defer");
    throw "boom";
}

fn outer() {
    defer println("outer defer");
    inner();
    println("unreached");
}

fn main() {
    try {
        outer();
    } catch (e) {
        println("caught ${e}");
    }
}
