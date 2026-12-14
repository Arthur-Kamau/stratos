package main;

fn find(id: int) Optional<int> {
    if id == 1 {
        return Some(42);
    }
    return None;
}

fn show(id: int) {
    when (find(id)) {
        Some(v) -> println(v);
        None -> println("none");
    }
}

fn main() {
    show(1);
    show(2);
}
