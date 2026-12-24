package main;

enum Shape {
    Circle(r: int),
    Rect(w: int, h: int)
}

fn main() {
    println(Shape.Circle(3));
    println(Shape.Rect(1, 2));
}
