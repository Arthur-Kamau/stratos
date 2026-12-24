package main;

class A {
    constructor() { }

    pub fn who() string {
        return "A";
    }

    pub fn intro() string {
        return "I am " + this.who();
    }
}

class B : A {
    constructor() { }

    pub fn who() string {
        return "B";
    }
}

class C : B {
    constructor() { }
}

fn main() {
    println(A().intro());
    println(B().intro());
    println(C().who());
    println(C().intro());
}
