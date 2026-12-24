package main;

use convert;

fn main() {
    println(convert.toInt("42") + 1);
    println(convert.toDouble("2.5") * 2);
    println(convert.toString(42) + "!");
    println(convert.toBool("true"));
    println(convert.toBool("false"));
    println(convert.toInt(3.9));
    println(convert.toFixed(3.14159, 2));
    println(convert.parseHex("ff"));
    println(convert.parseBinary("101"));
    println(convert.parseOct("17"));
}
