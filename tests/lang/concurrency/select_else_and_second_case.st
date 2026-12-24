package main;

use concurrent;

fn main() {
    val a = Channel<int>(1);
    val b = Channel<string>(1);
    select {
        case v <- a:
            println("a");
        else:
            println("nothing ready");
    }
    b.send("msg");
    select {
        case v <- a:
            println("a ${v}");
        case s <- b:
            println("b ${s}");
    }
}
