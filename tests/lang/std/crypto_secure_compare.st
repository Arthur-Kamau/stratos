package main;

use crypto;

fn main() {
    println(crypto.secureCompare("secret", "secret"));
    println(crypto.secureCompare("secret", "secreT"));
}
