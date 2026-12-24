package main;

fn main() {
    for i in 3..3 {
        println("never");
    }
    for i in 5..2 {
        println("never");
    }
    for i in 3..=3 {
        println("once");
    }
    for i in -2..1 {
        print(i);
    }
    println("");
    println("done");
}
