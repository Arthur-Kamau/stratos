package main;

enum Shape {
    Circle(radius: int),
    Square(side: int),
    Dot
}

fn main() {
    println("should not run");
    val s = Shape.Circle(2);
    when (s) {
        Shape.Circle(r), Shape.Square(side) -> println(r);
        else -> println("dot");
    }
}
