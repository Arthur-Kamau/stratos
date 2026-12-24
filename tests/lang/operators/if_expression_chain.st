package main;

fn size(n: int) string {
    return if (n < 10) "small" else if (n < 100) "medium" else "large";
}

fn main() {
    println(size(5));
    println(size(50));
    println(size(500));
    val x = (if (true) 1 else 2) + 10;
    println(x);
}
