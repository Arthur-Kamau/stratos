package main;

fn find(key: string) int? {
    if key == "a" { return Some("one"); }
    return None;
}

fn main() {
    println(find("a"));
}
