package main;

use concurrent;

fn main() {
    val wg = concurrent.newWaitGroup();
    val lock = concurrent.newMutex();
    var counter = 0;
    for i in 0..50 {
        wg.add(1);
        go fn() {
            lock.lock();
            counter = counter + 1;
            lock.unlock();
            wg.done();
        };
    }
    wg.wait();
    println(counter);
}
