package main;

use crypto;

fn main() {
    val a = crypto.randomBase64(9);
    val b = crypto.randomBase64(9);
    println(a.length());
    println(a != b);
}
