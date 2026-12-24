package main;

use time;

fn main() {
    println(time.isLeapYear(2024));
    println(time.isLeapYear(1900));
    println(time.isLeapYear(2000));
    println(time.isLeapYear(2023));
    println(time.daysInMonth(2024, 2));
    println(time.daysInMonth(2023, 2));
    println(time.daysInMonth(2023, 4));
    println(time.daysInMonth(2023, 12));
}
