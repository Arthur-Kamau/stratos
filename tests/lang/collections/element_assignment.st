package main;

var calls = 0;

fn next() int {
    calls += 1;
    return 0;
}

class Bag {
    pub var items: array<int>;

    constructor() {
        this.items = [1, 2, 3];
    }
}

fn main() {
    val a = [1, 2, 3];
    a[0] = 10;
    a[1] += 5;
    a[2]++;
    println(a);
    a[next()] *= 2;
    println(a[0]);
    println(calls);
    val names = ["x", "y"];
    names[1] = "z";
    println(names);
    val b = Bag();
    b.items[2] = 30;
    println(b.items);
    val m = {"k": 1};
    m["k"] += 41;
    m["n"] = 7;
    println(m["k"]);
    println(m["n"]);
}
