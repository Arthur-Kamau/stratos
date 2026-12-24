package main;

class Inner {
    pub var v: int;

    constructor(v: int) {
        this.v = v;
    }
}

class Outer {
    pub var inner: Inner;

    constructor() {
        this.inner = Inner(1);
    }

    pub fn total() int {
        return this.inner.v * 2;
    }
}

fn main() {
    val o = Outer();
    o.inner.v = 5;
    println(o.inner.v);
    o.inner.v += 2;
    println(o.total());
    o.inner = Inner(100);
    println(o.inner.v);
}
