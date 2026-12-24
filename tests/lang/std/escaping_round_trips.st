package main;

use csv;
use xml;
use json;

fn main() {
    val text = csv.stringify([["a,b", "c\"d\"e", "two\nlines"], ["1", " padded ", "3"]]);
    println(text);
    val rows = csv.parse(text).unwrap();
    println(rows.length());
    println(rows[0][0]);
    println(rows[0][1]);
    println(rows[0][2]);
    println("[${rows[1][1]}]");

    val n = xml.create("p");
    n.setText("<a> & <b> </p><script>");
    n.setAttr("t", "\"x\" & \"y\" <'z'>");
    val out = n.toString();
    println(out);
    val back = xml.parse(out);
    println(back.text());
    println(back.attr("t"));

    println(json.jsonStringify("a\"b\"c\\d\\e"));
}
