package main;

use concurrent;

fn main() {
    val wg = concurrent.newWaitGroup();
    val mu = concurrent.newMutex();
    var count = 0;
    wg.add(3);
    for i in 0..3 {
        go fn() {
            mu.lock();
            count += 1;
            mu.unlock();
            wg.done();
        };
    }
    wg.wait();
    println(count);
}
