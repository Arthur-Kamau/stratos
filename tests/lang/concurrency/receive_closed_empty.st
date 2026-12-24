package main;

use concurrent;

fn main() {
    val ch = Channel<int>();
    go fn() {
        ch.send(1);
        ch.close();
    };
    println(ch.receive());
    val after = ch.receive();
    println(after == None);
    println(ch.isClosed());
}
