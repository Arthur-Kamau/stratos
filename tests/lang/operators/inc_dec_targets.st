package main;

class C {
    pub var n: int;

    constructor() {
        this.n = 5;
    }

    pub fn down() {
        this.n--;
    }
}

fn main() {
    val c = C();
    c.down();
    c.n++;
    c.n++;
    println(c.n);
    val m = {"k": 1};
    m["k"]++;
    println(m["k"]);
    var i = 0;
    for j in 0..3 {
        i++;
    }
    println(i);
}
