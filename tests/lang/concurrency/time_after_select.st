package main;

use time;
use concurrent;

fn main() {
    val never = Channel<int>();
    select {
        case v <- never:
            println("value");
        case t <- time.after(30):
            println("timed out");
    }
    val ready = Channel<int>(1);
    ready.send(5);
    select {
        case v <- ready:
            println("value ${v}");
        case t <- time.after(1000):
            println("timed out");
    }
    val timer = time.after(10);
    val stamp = timer.receive();
    println(stamp.unix() > 0);
}
