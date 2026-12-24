package main;

class Box {
    pub var n: int;

    constructor(n: int) {
        this.n = n;
    }
}

fn main() {
    val m = "12" as? int;
    println(m);
    println(m ?: 0);
    println(m.isSome());
    when (m) {
        Some(x) -> println(x + 1);
        None -> println("none");
    }
    val bad = "zz" as? int;
    println(bad);
    when (bad) {
        Some(x) -> println(x);
        None -> println("none");
    }
    val d = 3 as? double;
    println(d);
    val b = Some(Box(4));
    println(b?.n);
}
