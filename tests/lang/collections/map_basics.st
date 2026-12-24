package main;

fn main() {
    val m = {"a": 1};
    println(m);
    println(m["a"]);
    println(m.length());
    m["b"] = 2;
    println(m.length());
    m["a"] = 10;
    println(m["a"] + m["b"]);
    val names = {"k": "v"};
    println(names["k"]);
    val nested = {"in": {"k": 5}};
    println(nested["in"]["k"]);
    val lists = {"xs": [1, 2]};
    println(lists["xs"][1]);
    val e: map<string, int> = {};
    println(e.length());
    e["x"] = 1;
    println(e["x"]);
}
