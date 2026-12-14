package main;

enum Shape {
    Circle(r: int),
    Rect(w: int, h: int),
    Empty
}

fn describe(s: Shape) string {
    return when (s) {
        Shape.Rect(1, h) -> "thin ${h}";
        Shape.Rect(w, _) if w > 10 -> "wide";
        Shape.Rect(w, h) -> "rect ${w}x${h}";
        Shape.Circle(r) -> "circle ${r}";
        else -> "empty";
    };
}

fn unwrap(o: Optional<Result<int, string>>) string {
    return when (o) {
        Some(Ok(v)) -> "ok ${v}";
        Some(Err(e)) -> "err ${e}";
        None -> "none";
    };
}

fn main() {
    println(describe(Shape.Rect(1, 5)));
    println(describe(Shape.Rect(20, 5)));
    println(describe(Shape.Rect(2, 3)));
    println(describe(Shape.Circle(4)));
    println(describe(Shape.Empty));
    println(unwrap(Some(Ok(1))));
    println(unwrap(Some(Err("bad"))));
    println(unwrap(None));
    val limit = 5;
    val r = when (5) {
        limit -> "equals the variable";
        else -> "other";
    };
    println(r);
}
