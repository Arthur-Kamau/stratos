package main;

interface Shape {
    fn area() float;
    fn name() string;
}

class Sq : Shape {
    var s: float;

    constructor(s: float) {
        this.s = s;
    }

    pub fn area() float {
        return this.s * this.s;
    }

    pub fn name() string {
        return "square";
    }
}

class Rect : Shape {
    var w: float;
    var h: float;

    constructor(w: float, h: float) {
        this.w = w;
        this.h = h;
    }

    pub fn area() float {
        return this.w * this.h;
    }

    pub fn name() string {
        return "rect";
    }
}

fn main() {
    val shapes: array<Shape> = [Sq(1.5), Rect(2.0, 3.5)];
    var total = 0.0;
    for s in shapes {
        println(s.name());
        total += s.area();
    }
    println(total);
}
