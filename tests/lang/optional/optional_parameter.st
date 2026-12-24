package main;

fn label(o: Optional<int>) string {
    return when (o) {
        Some(0) -> "zero";
        Some(n) if n < 0 -> "negative";
        Some(n) -> "value ${n}";
        None -> "nothing";
    };
}

fn main() {
    println(label(Some(0)));
    println(label(Some(-3)));
    println(label(Some(7)));
    println(label(None));
    val q: int? = Some(1);
    println(label(q));
}
