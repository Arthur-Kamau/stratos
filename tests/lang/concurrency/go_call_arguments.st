package main;

use concurrent;

fn worker(id: int, results: any, wg: any) {
    results.send(id * 10);
    wg.done();
}

fn main() {
    val wg = concurrent.newWaitGroup();
    val results = Channel<int>();
    for i in 1..=3 {
        wg.add(1);
        go worker(i, results, wg);
    }
    wg.wait();
    var total = 0;
    for n in 0..3 {
        total += results.receive();
    }
    println(total);
}
