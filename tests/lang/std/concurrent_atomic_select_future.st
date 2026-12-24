package main;

use concurrent;
use time;

fn main() {
    // AtomicInt: goroutines add without a mutex and nothing is lost
    val counter = concurrent.newAtomicInt(0);
    val wg = concurrent.newWaitGroup();
    for i in 0..8 {
        wg.add(1);
        go fn() {
            for j in 0..250 { counter.add(1); }
            wg.done();
        };
    }
    wg.wait();
    println(counter.load());
    println(counter.add(-2000));
    println(counter.compareAndSwap(0, 5));
    println(counter.compareAndSwap(0, 6));
    counter.store(9);
    println(counter.load());

    // concurrent.select: runs the handler of the case that is ready, gives its index
    val quiet = concurrent.newChannel<int>(1);
    val ready = concurrent.newChannel<string>(1);
    ready.send("message");
    val chosen = concurrent.select([
        concurrent.recvCase(quiet, fn() { println("quiet?"); }),
        concurrent.recvCase(ready, fn() { println("got ${ready.receive()}"); })
    ]);
    println(chosen);
    val sent = concurrent.select([concurrent.sendCase(quiet, 7, fn() { println("sent"); })]);
    println(sent);
    println(quiet.receive());

    // Channel.tryReceive never waits
    println(quiet.tryReceive());
    quiet.send(3);
    println(quiet.tryReceive());

    // concurrent.spawn gives a Future
    val quick = concurrent.spawn(fn() Result<int, Error> { return Ok(5); });
    println(quick.get().unwrap());
    println(quick.isDone());
    val slow = concurrent.spawn(fn() Result<int, Error> {
        time.sleep(time.milliseconds(400));
        return Ok(6);
    });
    println(slow.isDone());
    println(slow.getWithTimeout(time.milliseconds(20)).isErr());
    slow.cancel();
    println(slow.isDone());
    println(slow.get().isErr());

    // withTimeout gives the task's result, or an error when it takes too long
    println(concurrent.withTimeout(fn() Result<string, Error> { return Ok("in time"); }, time.seconds(5)).unwrap());
    val late = concurrent.withTimeout(fn() Result<string, Error> {
        time.sleep(time.milliseconds(400));
        return Ok("late");
    }, time.milliseconds(20));
    println(late.isErr());

    // A Ticker's channel can be read
    val ticker = time.newTicker(time.milliseconds(5));
    ticker.channel.receive();
    ticker.channel.receive();
    ticker.stop();
    println("two ticks");
}
