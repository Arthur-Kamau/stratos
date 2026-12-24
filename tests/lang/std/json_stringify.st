package main;

use encoding.json;

fn main() {
    println(json.jsonStringify(42));
    println(json.jsonStringify("s"));
    println(json.jsonStringify(true));
    println(json.jsonStringify([1, 2]));
}
