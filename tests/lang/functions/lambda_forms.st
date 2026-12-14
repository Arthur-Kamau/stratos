package main;

fn main() {
    val f = fn(x: int) int => x * 2;
    println(f(4));
    val g = fn(x: int) int {
        return x + 1;
    };
    println(g(1));
    val h = (x) => x * 2;
    println(h(2));
    val k = () => 5;
    println(k());
}
