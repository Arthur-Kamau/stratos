package main;

use async;

async fn value(n: int) int {
    await async.delay(10);
    return n;
}

async fn broken() int {
    throw "broken";
}

async fn run() {
    val doubled = value(4).then((n) => n * 2).then((n) => n + 1);
    println(await doubled);

    val rescued = broken().catch((e) => -1);
    println(await rescued);

    val untouched = value(3).catch((e) => -1);
    println(await untouched);

    val skipped = broken().then((n) => n + 1).catch((e) => "handled ${e}");
    println(await skipped);

    val f = value(9);
    println(f.await());
    println(f.isDone());
}

fn main() {
    run();
}
