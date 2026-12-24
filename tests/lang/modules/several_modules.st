package main;

use math;
use strings;
use convert;

fn main() {
    val n = math.max(3, 7);
    println(strings.repeat("ab", n - 5) + convert.toString(n));
}
