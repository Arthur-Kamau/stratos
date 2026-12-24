package main;

use encoding.json;

fn main() {
    val m = {"name": "ada", "tags": ["x", "y"], "nested": {"n": 1}};
    println(json.jsonStringify(m));
}
