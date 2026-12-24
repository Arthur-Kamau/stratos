package main;

async fn dbl(n: int) int {
    return n * 2;
}

fn main() {
    println(await dbl(4));
}
