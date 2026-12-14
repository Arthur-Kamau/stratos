package main;

enum Shape {
    Circle(r: int),
    Rect(w: int, h: int),
    Empty
}

fn area(s: Shape) int {
    return when (s) {
        Shape.Circle(r) -> 3 * r * r;
        Shape.Rect(w, h) -> w * h;
        Shape.Empty -> 0;
    };
}

fn main() {
    println(area(Shape.Circle(2)));
    println(area(Shape.Rect(2, 5)));
    println(area(Shape.Empty));
}
