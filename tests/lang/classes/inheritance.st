package main;

class A {
    pub var n: string;

    constructor(n: string) {
        this.n = n;
    }

    pub fn hi() string {
        return "A";
    }
}

class B : A {
    constructor(n: string) {
        this.n = n;
    }

    pub fn hi() string {
        return "B";
    }
}

fn main() {
    val b = B("x");
    println(b.hi());
    println(b.n);
    val a: A = b;
    println(a.hi());
}
