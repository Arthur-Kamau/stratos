package main;

class P {
    pub var x: int;

    constructor(x: int) {
        this.x = x;
    }

    pub fn toString() string {
        return "P(${this.x})";
    }
}

fn main() {
    val p = P(1);
    println(p.toString());
    println(p);
    println("${p}");
}
