package main;

fn main() {
    val m = {"a": 1};
    println(m.keys());
    println(m.values());
    for k in m.keys() {
        println(k);
    }
}
