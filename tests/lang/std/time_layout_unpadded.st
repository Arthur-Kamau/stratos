package main;

use time;

// The unpadded layout pieces: 1 month, 2 day, 3 hour (of 12), 4 minute, 5 second
fn main() {
    println(time.date(2024, 2, 29).format("Mon Jan 2 2006"));
    println(time.date(2024, 12, 5).format("Mon Jan 2 2006"));
    val t = time.dateTime(2024, 3, 7, 15, 4, 9);
    println(t.format("1/2/2006 3:4:5 PM"));
    println(t.format("01/02/2006 03:04:05 PM"));
    println(t.format("2 January 2006, 15:04"));
    println(t.format("_2 Jan 06"));
    val parsed = time.parse("7/3/2024 9:05", "2/1/2006 15:04").unwrap();
    println(parsed.format("2006-01-02 15:04:05"));
    println(time.parse("29 Feb 2024", "2 Jan 2006").unwrap().day());
}
