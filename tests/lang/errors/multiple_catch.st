package main;

class E1 {
    constructor() { }
}

class E2 {
    constructor() { }
}

fn t(n: int) {
    try {
        if n == 1 {
            throw E1();
        }
        throw E2();
    } catch (e: E1) {
        println("e1");
    } catch (e: E2) {
        println("e2");
    }
}

fn main() {
    t(1);
    t(2);
}
