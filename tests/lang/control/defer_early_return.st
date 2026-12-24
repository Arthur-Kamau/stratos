package main;

fn g(n: int) int {
    defer println("g defer");
    if n > 0 {
        println("early");
        return 1;
    }
    defer println("late defer");
    println("late");
    return 0;
}

fn main() {
    println(g(1));
    println(g(0));
}
