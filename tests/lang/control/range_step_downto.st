package main;

fn main() {
    var out = "";
    for i in 0..10 step 3 {
        out = out + i + " ";
    }
    println(out);
    out = "";
    for i in 1..=9 step 4 {
        out = out + i + " ";
    }
    println(out);
    out = "";
    for i in 5 downTo 1 {
        out = out + i + " ";
    }
    println(out);
    out = "";
    for i in 10 downTo 1 step 4 {
        out = out + i + " ";
    }
    println(out);
    val n = 3;
    println((n downTo 1).length());
}
