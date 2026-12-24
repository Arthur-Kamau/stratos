package main;

use json;
use io;

fn main() {
    val compact = json.newEncoder("", true);
    println(compact.encode({"b": [1, 2], "a": "x"}));
    val pretty = json.newEncoder("  ", true);
    println(pretty.encode({"list": [1, {"k": true}], "empty": [], "text": "a \"b\" {c}"}));

    val strict = json.newDecoder(false, false);
    println(strict.decode("{\"a\": 1}").isOk());
    println(strict.decode("{\"a\": 1,}").isErr());
    println(strict.decode("{\"a\": 1 // no\n}").isErr());

    val relaxed = json.newDecoder(true, true);
    val value = relaxed.decode("{\n  // a comment\n  \"a\": [1, 2,], /* another */\n  \"s\": \"// kept\",\n}").unwrap();
    println(value.get("a").unwrap().asArray().length());
    println(value.get("s").unwrap().asString());

    val dir = io.tempDir("stratos-json").unwrap();
    val path = io.join([dir, "data.json"]);
    println(pretty.encodeToFile({"n": 1}, path).isOk());
    println(io.readFile(path).unwrap());
    println(relaxed.decodeFromFile(path).unwrap().get("n").unwrap().asNumber());
    println(relaxed.decodeFromFile(io.join([dir, "missing.json"])).isErr());
    io.removeDirAll(dir);
}
