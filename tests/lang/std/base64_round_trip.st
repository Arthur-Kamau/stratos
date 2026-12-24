package main;

use base64;

fn main() {
    println(base64.encodeString("hello"));
    println(base64.encodeString("a"));
    println(base64.encodeString("ab"));
    println(base64.encodeString("abc"));
    println(base64.isValid("aGVsbG8="));
    when (base64.decodeString("aGVsbG8=")) {
        Ok(v) -> println(v);
        Err(e) -> println("decode failed");
    }
    println(base64.quickDecode(base64.encodeString("round trip")));
}
