package main;

async fn f() int {
    return 5;
}

async fn run() {
    val v = await f();
    println(v);
}

fn main() {
    run();
}
