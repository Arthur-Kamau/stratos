package main;

class Dog {
    constructor() { }
}

class Cat {
    constructor() { }
}

fn kind(v: any) string {
    return when (v) {
        is Dog -> "dog";
        is Cat -> "cat";
        is float -> "float";
        is bool -> "bool";
        is int -> "int";
        else -> "other";
    };
}

fn main() {
    println(kind(Dog()));
    println(kind(Cat()));
    println(kind(1.5));
    println(kind(false));
    println(kind(3));
    println(kind("s"));
}
