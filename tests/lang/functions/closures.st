package main;

fn counter() fn() int {
    var c = 0;
    return fn() int {
        c += 1;
        return c;
    };
}

fn main() {
    val f = counter();
    f();
    println(f());
    val g = counter();
    println(g());
}
