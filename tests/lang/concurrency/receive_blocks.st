package main;

use concurrent;

fn main() {
    val ch = Channel<string>();
    go fn() {
        concurrent.sleep(20);
        ch.send("late");
    };
    println(ch.receive());
}
