package main;

use concurrent;

fn main() {
    val done = Channel<bool>();
    var total = 0;
    go fn() {
        for i in 1..=4 {
            total += i;
        }
        done.send(true);
    };
    done.receive();
    println(total);
}
