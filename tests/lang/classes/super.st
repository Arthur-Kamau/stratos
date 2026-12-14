package main;

class A {
    pub var n: string;

    constructor(n: string) {
        this.n = n;
    }

    pub fn hi() string {
        return "A ${this.n}";
    }
}

class B : A {
    constructor(n: string) {
        super(n);
    }

    pub fn hi() string {
        return "B " + super.hi();
    }
}

fn main() {
    val b = B("x");
    println(b.hi());
}
