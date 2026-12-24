package main;

class A {
    pub var x: int = 5;
    pub var s: string = "d";

    pub fn get() int {
        return this.x;
    }
}

fn main() {
    val a = A();
    println(a.x);
    println(a.s);
    a.x = 7;
    println(a.get());
}
