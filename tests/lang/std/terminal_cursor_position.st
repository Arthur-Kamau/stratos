package main;

use terminal;

// Not on a terminal (the suite's output is captured): [0, 0]
fn main() {
    val position = terminal.getCursorPosition();
    println(position.length());
    println(position);
}
