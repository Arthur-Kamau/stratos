package main;

fn find(id: int) int? {
    return None;
}

fn main() {
    println("should not run");
    val v = when (find(1)) {
        Some(n) -> n;
    };
    println(v);
}
