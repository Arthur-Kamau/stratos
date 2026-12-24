package main;

use concurrent;

fn main() {
    val ch = Channel<int>();
    go fn() {
        for i in 0..3 {
            ch.send(i * 10);
        }
    };
    println(ch.receive());
    println(ch.receive());
    println(ch.receive());
}
