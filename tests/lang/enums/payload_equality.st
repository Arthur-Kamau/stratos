package main;

enum Shape {
    Circle(r: int),
    Rect(w: int, h: int),
    Empty
}

fn main() {
    val a = Shape.Circle(2);
    println(a == Shape.Circle(2));
    println(a == Shape.Circle(3));
    println(a == Shape.Rect(1, 2));
    println(Shape.Empty == Shape.Empty);
}
