package main;

use fixture_lib;

// A function declared without a body that nothing implements is an error at check
// time, before anything runs. (Every such function of std has an implementation:
// scripts/std-natives.py keeps it so. The module here is the suite's own.)
fn main() {
    println("should not run");
    println(fixture_lib.missing(1));
}
