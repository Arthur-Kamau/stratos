package main;

fn main() {
    try {
        val a = [1];
        println(a[5]);
    } catch (e: Error) {
        println("caught");
    }
    println("end");
}
