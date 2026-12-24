package main;

enum Color {
    Red,
    Green,
    Blue
}

enum Dir {
    Up,
    Down
}

fn name(c: Color) string {
    return when (c) {
        Color.Red -> "red";
        Color.Green -> "green";
        Color.Blue -> "blue";
    };
}

fn main() {
    val c = Color.Green;
    println(name(c));
    println(c == Color.Green);
    println(c == Color.Red);
    println(c != Color.Red);
    println(c != Color.Green);
    var d = Dir.Up;
    d = Dir.Down;
    println(d == Dir.Down);
    for x in [Color.Red, Color.Blue] {
        println(name(x));
    }
    when (d) {
        Dir.Up, Dir.Down -> println("vertical");
    }
}
