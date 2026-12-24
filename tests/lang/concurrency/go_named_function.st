package main;

use concurrent;

fn worker(ch: Channel<int>, n: int) {
    ch.send(n * n);
}

fn main() {
    val ch = Channel<int>();
    go worker(ch, 4);
    println(ch.receive());
}
