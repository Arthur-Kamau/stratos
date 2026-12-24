package main;

fn main() {
    try {
        val z = 0;
        println(1 / z);
    } catch (e) {
        println("caught");
    }
    println("end");
}
