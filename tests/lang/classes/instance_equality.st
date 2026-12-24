package main;

class Box {
    pub var v: int;

    constructor(v: int) {
        this.v = v;
    }
}

fn main() {
    val a = Box(1);
    val b = a;
    val c = Box(1);
    println(a == b);
    println(a == c);
}
