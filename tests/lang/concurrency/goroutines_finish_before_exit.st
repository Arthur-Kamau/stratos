package main;

use concurrent;

fn main() {
    go fn() {
        concurrent.sleep(10);
        println("goroutine done");
    };
    println("main done");
}
