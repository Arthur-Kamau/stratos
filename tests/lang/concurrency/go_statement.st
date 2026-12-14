package main;

use concurrent;

fn main() {
    val ch = Channel<int>();
    go fn() { ch.send(42); };
    println(ch.receive());
}
