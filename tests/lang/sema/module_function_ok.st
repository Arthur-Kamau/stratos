package main;

use fixture_lib;

// A public function of the module may call its private one
fn main() {
    println(fixture_lib.fine(1));
}
