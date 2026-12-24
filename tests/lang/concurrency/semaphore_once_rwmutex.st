package main;

use concurrent;

fn main() {
    val slots = concurrent.newSemaphore(2);
    val wg = WaitGroup();
    val guard = Mutex();
    var running = 0;
    var peak = 0;
    for i in 0..6 {
        wg.add(1);
        go fn() {
            slots.acquire();
            guard.lock();
            running = running + 1;
            if running > peak {
                peak = running;
            }
            guard.unlock();
            concurrent.sleep(5);
            guard.lock();
            running = running - 1;
            guard.unlock();
            slots.release();
            wg.done();
        }();
    }
    wg.wait();
    println(peak <= 2);
    println(slots.tryAcquire());
    println(slots.tryAcquire());
    println(slots.tryAcquire());

    val once = concurrent.newOnce();
    var calls = 0;
    for i in 0..3 {
        once.do(fn() { calls = calls + 1; });
    }
    println(calls);

    val rw = concurrent.newRWMutex();
    rw.rLock();
    rw.rLock();
    rw.rUnlock();
    rw.rUnlock();
    rw.lock();
    rw.unlock();
    println("rw ok");

    val results = concurrent.newBufferedChannel(4);
    concurrent.goWithArgs(fn(a: int, b: int) { results.send(a + b); }, [2, 3]);
    println(results.receive());
}
