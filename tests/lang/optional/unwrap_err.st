package main;

fn main() {
    val b: Result<int, string> = Err("bad input");
    println(b.unwrap());
}
