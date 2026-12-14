package main;

fn id<T>(x: T) T {
    return x;
}

class Box<T> {
    pub var v: T;

    constructor(v: T) {
        this.v = v;
    }
}

fn main() {
    println(id<int>(3));
    println(id("s"));
    val b = Box<int>(4);
    println(b.v);
}
