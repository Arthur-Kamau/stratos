package main;

fn name(n: int) string {
    return when (n) {
        0 -> "zero";
        1, 2, 3 -> "small";
        in 4..=9 -> "digit";
        else -> "big";
    };
}

fn main() {
    println(name(0));
    println(name(3));
    println(name(9));
    println(name(10));
    val s = "b";
    when (s) {
        "a" -> println("A");
        "b" -> println("B");
        else -> println("?");
    }
    val r = when (true) {
        true -> 1;
        false -> 0;
    };
    println(r);
    val neg = when (-5) {
        in -10..0 -> "negative";
        else -> "other";
    };
    println(neg);
    val c = 'b';
    when (c) {
        'a' -> println("char a");
        'b' -> println("char b");
        else -> println("other char");
    }
}
