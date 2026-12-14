package main;

fn main() {
    val m: map<string, int> = {"alice": 1, "bob": 2};
    println(m["alice"]);
    m["carol"] = 3;
    println(m["carol"]);
    println(m.length());
    println(m.has("bob"));
    println(m.has("dave"));
}
