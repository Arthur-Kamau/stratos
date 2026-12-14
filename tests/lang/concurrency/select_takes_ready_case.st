package main;

use concurrent;

fn main() {
    val ch = Channel<int>(1);
    ch.send(42);
    select {
        case v <- ch:
            println(v);
        else:
            println("else");
    }
}
