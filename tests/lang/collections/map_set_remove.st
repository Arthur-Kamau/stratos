package main;

fn main() {
    val m = {"a": 1, "b": 2};
    m.set("c", 3);
    println(m["c"]);
    println(m.length());
    m.remove("a");
    println(m.has("a"));
    println(m.has("b"));
    println(m.length());
}
