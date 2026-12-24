package main;

use regex;

fn main() {
    println(regex.matches("[0-9]+", "123"));
    println(regex.matches("[0-9]+", "abc"));
    if regex.matches("^[a-z]+$", "abc") {
        println("letters");
    }
}
