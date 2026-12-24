package main;

fn main() {
    var c = 0;
    val inc = fn() {
        c += 1;
    };
    inc();
    inc();
    println(c);
    var x = 1;
    val getx = () => x;
    x = 2;
    println(getx());
    val base = 10;
    val addBase = fn(n: int) int => n + base;
    println(addBase(5));
}
