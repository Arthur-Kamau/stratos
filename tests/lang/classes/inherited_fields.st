package main;

class A {
    pub var n: int;

    constructor() {
        this.n = 1;
    }
}

class B : A {
    pub var m: int;

    constructor() {
        this.n = 2;
        this.m = 3;
    }

    pub fn sum() int {
        return this.n + this.m;
    }
}

fn main() {
    val b = B();
    println(b.sum());
    println(b.n);
    b.n = 10;
    println(b.sum());
}
