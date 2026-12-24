package main;

fn deep() {
    throw "deep boom";
}

fn mid() {
    deep();
}

fn main() {
    mid();
    println("unreached");
}
