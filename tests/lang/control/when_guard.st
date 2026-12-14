package main;

fn main() {
    val x = 5;
    val r = when (x) {
        n if n > 3 -> "big";
        else -> "small";
    };
    println(r);
}
