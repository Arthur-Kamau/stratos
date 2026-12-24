package main;

use async;
use time;

async fn after(ms: int, label: string) string {
    await async.delay(ms);
    return label;
}

async fn slowParent() string {
    val child = after(3000, "child");
    return await child;
}

// The losers of a race and a task that ran out of time do not keep the program alive:
// this ends in well under the 3 seconds the slow tasks would take
async fn main() {
    val started = time.now();
    val first = await async.race([after(3000, "slow"), after(10, "fast"), slowParent()]);
    println(first);
    try {
        await async.timeout(after(3000, "never"), 20);
    } catch (e) {
        println("timed out");
    }
    println(time.now().sub(started).getMilliseconds() < 1500);
}
