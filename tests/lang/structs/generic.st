package main;

struct Pair<T> {
    a: T;
    b: T;
}

fn main() {
    val p = Pair<int> { a: 1, b: 2 };
    println(p.a + p.b);
}
