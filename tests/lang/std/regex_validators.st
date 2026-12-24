package main;

use regex;

fn main() {
    println(regex.isEmail("a@b.co"));
    println(regex.isEmail("nope"));
    println(regex.isInteger("123"));
    println(regex.isHexColor("#ff00aa"));
}
