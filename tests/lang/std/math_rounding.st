package main;

use math;

fn main() {
    println(math.floor(2.7));
    println(math.ceil(2.1));
    println(math.round(2.5));
    println(math.round(2.4));
    println(math.trunc(-2.7));
    println(math.abs(-2.5));
    println(math.pow(2.0, 10.0));
    println(math.sqrt(16.0));
    println(math.cbrt(27.0));
    println(math.min(3, 1));
    println(math.max(2.5, 1.5));
    println(math.sign(-4.0));
    println(math.sign(0.0));
    println(math.sin(0.0));
    println(math.cos(0.0));
    println(math.exp(0.0));
    println(math.ln(1.0));
}
