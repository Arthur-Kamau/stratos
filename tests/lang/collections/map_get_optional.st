package main;

class P {
    pub var n: int;

    constructor(n: int) {
        this.n = n;
    }
}

fn main() {
    val m = {"b": 2, "a": 1, "c": 3};
    val missing = m.get("zz");
    println(missing);
    println(missing == None);
    println(m.get("zz") ?: "d");
    println(m.get("a"));
    println(m.get("a") ?: 0);
    println(m.getOrDefault("zz", 9));
    println(m["a"]);
    when (m.get("b")) {
        Some(v) -> println("has ${v}");
        None -> println("none");
    }
    when (m.get("q")) {
        Some(v) -> println("has ${v}");
        None -> println("none");
    }
    val people = {"ada": P(36)};
    println(people.get("ada")?.n);
    println(people.get("bob")?.n);

    // entries(), first() and last() follow key order, like iteration
    for k in m {
        print(k + " ");
    }
    println("");
    for e in m.entries() {
        print(e.first + "=" + e.second + " ");
    }
    println("");
    println(m.first());
    println(m.last());
    val empty: map<string, int> = {};
    println(empty.first());
    println(empty.last() == None);
}
