package main;

class A {
    constructor() { }

    pub fn hi() string {
        return "A.hi";
    }

    pub fn who() string {
        return "A";
    }
}

class B : A {
    constructor() { }

    pub fn who() string {
        return "B";
    }
}

fn main() {
    val b = B();
    println(b.who());
    println(b.hi());
}
