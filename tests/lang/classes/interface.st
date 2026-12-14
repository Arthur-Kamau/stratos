package main;

interface Shape {
    fn area() float;
}

class Square : Shape {
    var side: float;

    constructor(side: float) {
        this.side = side;
    }

    pub fn area() float {
        return this.side * this.side;
    }
}

fn show(s: Shape) {
    println(s.area());
}

fn main() {
    show(Square(1.5));
}
