package main;

use regex;

fn main() {
    println(regex.replaceAll("[0-9]+", "abc123def456", "NUM"));
    println(regex.split(",", "apple,banana,cherry"));
    println(regex.find("[0-9]+", "hello123world"));
}
