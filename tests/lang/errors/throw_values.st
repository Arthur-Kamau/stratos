package main;

class MyErr {
    pub var message: string;
    pub var code: int;

    constructor(m: string, c: int) {
        this.message = m;
        this.code = c;
    }
}

fn risky(n: int) int {
    if n < 0 {
        throw "negative";
    }
    return n * 2;
}

fn main() {
    try {
        println(risky(2));
        println(risky(-1));
        println("unreached");
    } catch (e) {
        println("caught: ${e}");
    }
    try {
        throw 42;
    } catch (e) {
        println(e + 1);
    }
    try {
        throw MyErr("bad", 7);
    } catch (e) {
        println(e.message);
        println(e.code);
    }
    try {
        throw MyErr("typed", 1);
    } catch (e: MyErr) {
        println(e.message);
    }
    try {
        throw Error("oops");
    } catch (e: Error) {
        println(e.message);
    }
    println("end");
}
