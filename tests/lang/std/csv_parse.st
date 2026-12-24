package main;

use encoding.csv;

fn main() {
    val rows = csv.parse("name,age\nada,36\n").unwrap();
    println(rows.length());
    println(rows[1][0]);
    println(csv.stringify(rows));
}
