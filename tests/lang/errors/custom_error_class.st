package main;

class NotFound : Error {
    pub var path: string;

    constructor(path: string) {
        super("not found: ${path}");
        this.path = path;
    }
}

class Timeout : Error {
    constructor() {
        super("timed out");
    }
}

fn load(path: string) string {
    if path == "slow" {
        throw Timeout();
    }
    throw NotFound(path);
}

fn main() {
    try {
        load("a.txt");
    } catch (e: NotFound) {
        println("NotFound: ${e.message} (${e.path})");
    }
    try {
        load("b.txt");
    } catch (e: Error) {
        println("Error: ${e.message}");
    }
    try {
        load("slow");
    } catch (e: NotFound) {
        println("wrong clause");
    } catch (e: Timeout) {
        println("Timeout: ${e.message}");
    }
    try {
        load("c.txt");
    } catch (e) {
        println("any: ${e.message}");
    }
    val plain = Error("plain");
    println(plain.message);
    try {
        throw plain;
    } catch (e: NotFound) {
        println("wrong clause");
    } catch (e: Error) {
        println("plain caught: ${e.message}");
    }
}
