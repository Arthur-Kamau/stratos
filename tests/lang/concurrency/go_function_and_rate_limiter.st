package main;

use concurrent;
use time;
use json;

fn main() {
    val done = Channel<string>();
    go(() => { done.send("go as a function"); });
    println(done.receive());
    concurrent.go(() => { done.send("concurrent.go"); });
    println(done.receive());

    // 20 tokens, one back every 50 ms; the refill loop does not keep the program alive
    val limiter = concurrent.newRateLimiter(20);
    var got = 0;
    for i in 0..30 {
        if limiter.tryAcquire() {
            got = got + 1;
        }
    }
    println(got);
    time.sleep(200);
    println(limiter.tryAcquire());

    val m = {"a": 1};
    println(json.jsonStringify({"present": m.get("a"), "absent": m.get("zz")}));
}
