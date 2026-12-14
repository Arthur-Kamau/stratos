package main;

use concurrent;

fn main() {
    val ch = Channel<int>(1);
    ch.send(7);
    println(ch.receive());
}
