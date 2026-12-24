package main;

use fixture_lib;

// wrapper() has a body, but it calls missing(), which nothing implements
fn main() {
    println("should not run");
    println(fixture_lib.wrapper(1));
}
