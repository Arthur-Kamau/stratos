package main;

fn find(id: int) Optional<string> {
    if id == 1 {
        return Some("ada");
    }
    return None;
}

fn main() {
    val a = find(1);
    val b = find(2);
    println(a.isSome());
    println(a.unwrap());
    println(a.unwrapOr("nobody"));
    println(b.unwrapOr("nobody"));
}
