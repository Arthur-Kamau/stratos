package main;

fn bad() {
    throw "boom";
}

fn main() {
    try {
        bad();
        println("not reached");
    } catch (e) {
        println("caught ${e}");
    } finally {
        println("finally");
    }
    println("end");
}
