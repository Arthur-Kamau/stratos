package main;

class Box {
    pub var v: int;

    constructor(v: int) {
        this.v = v;
    }
}

fn bump(b: Box) {
    b.v += 1;
}

fn main() {
    val a = Box(1);
    val b = a;
    b.v = 5;
    println(a.v);
    bump(a);
    println(b.v);
    val boxes = [Box(1), Box(2)];
    boxes[1].v = 20;
    println(boxes[1].v);
}
