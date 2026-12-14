package main;

fn a() string {
    println("a ran");
    return "big";
}

fn b() string {
    println("b ran");
    return "small";
}

fn main() {
    val n = 3;
    val t = if (n > 2) a() else b();
    println(t);
}
