package main;

fn main() {
    val a: Optional<string> = None;
    val b: string? = Some("set");
    println(a ?: "default");
    println(b ?: "default");
}
