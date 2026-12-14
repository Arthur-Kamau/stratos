package main;

fn pick(c: int) string {
    return when (c) {
        in 4..10 -> "exclusive";
        in 10..=12 -> "inclusive";
        else -> "other";
    };
}

fn main() {
    println(pick(4));
    println(pick(9));
    println(pick(10));
    println(pick(12));
    println(pick(13));
}
