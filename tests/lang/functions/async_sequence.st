package main;

async fn dbl(n: int) int {
    return n * 2;
}

async fn fail() int {
    throw "async boom";
}

async fn run() {
    val a = await dbl(2);
    val b = await dbl(a);
    println(a + b);
    try {
        val c = await fail();
        println("unreached");
    } catch (e) {
        println("caught ${e}");
    }
}

fn main() {
    run();
    println("after run");
}
