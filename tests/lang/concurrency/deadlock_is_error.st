package main;

use concurrent;

fn main() {
    val ch = Channel<int>();
    println(ch.receive());
}
