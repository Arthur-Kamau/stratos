package main;

class U {
    pub var name: string;
    pub var age: int;

    constructor() {
        this.name = "u";
        this.age = 3;
    }
}

fn pair() array<int> {
    return [7, 8];
}

fn main() {
    val (a, b, c) = [1, 2, 3];
    println(a + b + c);
    val (x, y) = pair();
    println(x * y);
    var (m, n) = [1, 2];
    m = 10;
    println(m + n);
    val (s, t) = ["s", "t"];
    println(s + t);
    val {name, age} = U();
    println(name);
    println(age);
}
