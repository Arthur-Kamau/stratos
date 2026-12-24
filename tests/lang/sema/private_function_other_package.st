package main;

use fixture_lib;

// hidden() is `private fn` in fixture_lib: only that package may call it
fn main() {
    println("should not run");
    println(fixture_lib.hidden());
}
