package main;

fn main() {
    val add = (a: int, b: int) int => a + b;
    println(add(2, 3));
    val shout = (s: string) string => s + "!";
    println(shout("hi"));
    val block = (x: int) int => {
        return x * x;
    };
    println(block(4));
}
