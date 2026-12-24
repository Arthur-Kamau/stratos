package main;

fn main() {
    val m = {"a": 1, "b": 2};
    println(m.isEmpty());
    println(m.containsValue(2));
    println(m.containsValue(9));
    m.merge({"b": 20, "c": 3});
    println(m);
    var keys = "";
    for k in m {
        keys = keys + k;
    }
    println(keys);
    m.clear();
    println(m.isEmpty());
    println(m.length());
}
