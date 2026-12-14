package main;

fn main() {
    val x = 2;
    val r = when (x) {
        1 -> "one";
        2, 3 -> "two or three";
        else -> "other";
    };
    println(r);
}
