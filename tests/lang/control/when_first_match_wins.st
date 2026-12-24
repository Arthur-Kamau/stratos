package main;

fn main() {
    val x = 7;
    val f = when (x) {
        n if n % 2 == 0 -> "even";
        n if n > 5 -> "odd big";
        n if n > 0 -> "odd small";
        else -> "non-positive";
    };
    println(f);
    val g = when {
        x < 5 -> "low";
        x < 10 -> "mid";
        x < 100 -> "high";
        else -> "huge";
    };
    println(g);
    when (x) {
        in 0..10 -> println("first range");
        in 5..10 -> println("second range");
        else -> println("else");
    }
}
