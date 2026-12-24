package main;

use encoding.json;

fn main() {
    println(json.validate("{\"a\": 1}"));
    println(json.validate("{bad"));
}
