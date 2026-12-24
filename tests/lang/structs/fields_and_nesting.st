package main;

struct Point {
    x: int;
    y: int;
}

struct Line {
    a: Point;
    b: Point;
}

fn sum(p: Point) int {
    return p.x + p.y;
}

fn origin() Point {
    return Point { x: 0, y: 0 };
}

fn main() {
    var p = Point { x: 1, y: 2 };
    println(p.x + p.y);
    p.x = 10;
    println(p.x);
    println(sum(p));
    val l = Line { a: origin(), b: p };
    println(l.a.x);
    println(l.b.x);
    val ps = [Point { x: 1, y: 1 }, Point { x: 2, y: 2 }];
    println(ps[1].x);
    val q = Point { y: 4, x: 3 };
    println(q.x);
}
