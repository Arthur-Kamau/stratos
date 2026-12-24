package main;

class P {
    pub var n: int;

    constructor(n: int) {
        this.n = n;
    }
}

fn main() {
    val xs = [5, 6, 7];
    val hit = xs.find((x) => x > 5);
    println(hit);
    println(hit ?: 0);
    when (hit) {
        Some(x) -> println("some ${x}");
        None -> println("none");
    }
    val miss = xs.find((x) => x > 50);
    println(miss == None);
    println(miss ?: -1);
    when (miss) {
        Some(x) -> println("some ${x}");
        None -> println("none");
    }
    val empty: array<int> = [];
    println(empty.first());
    println(empty.last() == None);
    println(empty.first() ?: -1);
    println(xs.indexOf(7));
    println(xs.indexOf(70));
    println("hello".indexOf("l"));
    println("hello".indexOf("z"));
    val ps = [P(1), P(2)];
    println(ps.find((p) => p.n == 2)?.n);
    println(ps.find((p) => p.n == 9)?.n);
}
