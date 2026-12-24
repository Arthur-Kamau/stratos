package main;

// throw, go, if-expressions, ?:, ?. and stepped ranges are syntax, not hidden functions
fn main() {
    println("should not run");
    __throw("x");
    val v = __if_expr(true, 1, 2);
}
