package main;

interface Shape {
    fn area(scale: float) float;
    fn name() string;
}

class Square : Shape {
    pub fn area() string {
        return "x";
    }

    pub fn name() string {
        return "square";
    }
}

fn main() {
    println("should not run");
}
