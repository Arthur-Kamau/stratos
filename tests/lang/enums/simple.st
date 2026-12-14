package main;

enum Color {
    Red,
    Green,
    Blue
}

fn main() {
    val c = Color.Red;
    when (c) {
        Color.Red -> println("red");
        else -> println("other");
    }
    println(c == Color.Red);
    println(c == Color.Blue);
}
