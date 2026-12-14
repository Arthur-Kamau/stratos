package main;

struct Point {
    x: int;
    y: int;
}

fn main() {
    val p = Point { x: 1, y: 2 };
    println(p.x);
    println(p);
}
