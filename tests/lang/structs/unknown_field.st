package main;

struct P {
    x: int;
}

fn main() {
    val p = P { x: 1, zz: 2 };
    println(p.x);
}
