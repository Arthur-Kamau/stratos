package main;

use async;

async fn work(name: string, ms: int) string {
    println("start ${name}");
    await async.delay(ms);
    println("end ${name}");
    return name;
}

async fn run() {
    // Both are started before either is awaited, so they overlap
    val slow = work("slow", 120);
    val fast = work("fast", 20);
    val a = await slow;
    val b = await fast;
    println("${a} ${b}");
}

fn main() {
    run();
    println("after run");
}
