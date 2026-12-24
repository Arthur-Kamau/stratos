package main;

use async;

async fn after(ms: int, value: int) int {
    await async.delay(ms);
    return value;
}

async fn fail(ms: int) int {
    await async.delay(ms);
    throw "task failed";
}

async fn run() {
    val results = await async.all([after(60, 1), after(10, 2), after(30, 3)]);
    println(results);

    val first = await async.race([after(150, 1), after(10, 2)]);
    println(first);

    val thunks = await async.all([() => 10, () => 20]);
    println(thunks);

    try {
        await async.all([after(10, 1), fail(20)]);
        println("unreached");
    } catch (e) {
        println("all: ${e}");
    }

    val quick = await async.timeout(after(10, 7), 500);
    println(quick);
    try {
        await async.timeout(after(400, 7), 30);
        println("unreached");
    } catch (e) {
        println("timeout: ${e.message}");
    }
}

fn main() {
    run();
}
