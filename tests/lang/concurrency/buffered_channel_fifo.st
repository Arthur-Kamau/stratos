package main;

use concurrent;

fn main() {
    val ch = Channel<int>(3);
    ch.send(1);
    ch.send(2);
    ch.send(3);
    println(ch.receive());
    println(ch.receive());
    println(ch.receive());
    val s = Channel<string>(1);
    s.send("hi");
    println(s.receive());
}
