package main;

fn sq(x: int) int {
    return x * x;
}

fn inc(x: int) int {
    return x + 1;
}

fn add(x: int, y: int) int {
    return x + y;
}

fn main() {
    println(5 |> sq() |> inc());
    println(5 |> sq |> inc);
    println(5 |> add(2));
}
