package main;

use concurrent;

fn main() {
    val m = concurrent.newMutex();
    m.lock();
    println(m.tryLock());
    m.unlock();
    println(m.tryLock());
    m.unlock();
    val wg = concurrent.newWaitGroup();
    wg.add(2);
    wg.done();
    wg.done();
    wg.wait();
    println("waited");
}
