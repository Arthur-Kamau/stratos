package main;

class A {
    private var x: int;

    constructor() {
        this.x = 1;
    }

    private fn f() int {
        return this.x;
    }

    pub fn g() int {
        return this.f();
    }
}

fn main() {
    println(A().g());
}
