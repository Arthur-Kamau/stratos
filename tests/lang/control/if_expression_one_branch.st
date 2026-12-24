package main;

fn left() int {
    println("left runs");
    return 1;
}

fn right() int {
    println("right runs");
    return 2;
}

// Only the chosen branch of an if-expression or a ternary runs
fn main() {
    val a = if (true) left() else right();
    val b = if (false) left() else right();
    val c = a > b ? left() : right();
    println("${a} ${b} ${c}");
    val nested = if (a == 1) (if (b == 2) "both" else "a only") else "neither";
    println(nested);
    println((if (a > 5) "big" else "small") + "!");
}
