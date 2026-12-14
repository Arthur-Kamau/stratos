package main;

interface Shape {
    fn area() float;
}

class Square : Shape {
    constructor() { }
}

fn main() {
    println("should not run");
}
