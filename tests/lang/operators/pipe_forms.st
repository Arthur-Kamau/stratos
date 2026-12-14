package main;

use math;

fn sq(x: int) int {
    return x * x;
}

fn main() {
    val twice = fn(x: int) int => x * 2;
    println(3 |> twice);
    println(3 |> sq |> twice);
    println(16.0 |> math.sqrt);
    println(-4 |> math.abs());
}
