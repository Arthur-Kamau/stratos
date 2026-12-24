package main;

use concurrent;

fn main() {
    val ch = Channel<int>(2);
    println(ch.isClosed());
    ch.send(1);
    ch.close();
    println(ch.isClosed());
}
