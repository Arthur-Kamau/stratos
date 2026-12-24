package main;

use json;

fn main() {
    val doc = json.jsonParse("{\"name\": \"Ada\", \"tags\": [\"a\", \"b\", [1, 2.5, null]], \"address\": {\"city\": \"London\", \"zip\": 123}, \"ok\": true, \"note\": \"line\\nbreak \\u00e9\"}");
    println(doc.isObject());
    println(doc.keys());
    println(doc.get("name").unwrap().asString());
    val tags = doc.get("tags").unwrap();
    println(tags.isArray());
    println(tags.length());
    println(tags.getAt(1).unwrap().asString());
    val inner = tags.getAt(2).unwrap().asArray();
    println(inner.length());
    println(inner[0].asInt());
    println(inner[1].asNumber());
    println(inner[2].isNull());
    println(doc.get("address").unwrap().get("city").unwrap().asString());
    println(doc.get("address")?.get("zip")?.asInt());
    println(doc.get("missing") == None);
    println(doc.get("ok").unwrap().asBool());
    println(doc.get("note").unwrap().asString());
    println(json.jsonStringify(doc));
    println(json.jsonParse("[1, [2, [3, []]], {}]").toString());
    try {
        json.jsonParse("{\"a\": [1, 2");
        println("unreached");
    } catch (e) {
        println("invalid: ${e.message}");
    }
}
