package main;

use io;

fn main() {
    io.printf("%d items\n", 3);
    io.printf("[%5d] [%-5d] [%05d]\n", 42, 42, 42);
    io.printf("%.2f %8.3f %e\n", 3.14159, 2.5, 1500.0);
    io.printf("%s and %10s|%-6s|\n", "text", "right", "left");
    io.printf("%x %X %o %c\n", 255, 255, 8, 65);
    io.printf("100%% of %s\n", "it");
    io.printf("{} then {}\n", 1, "two");
    io.printf("no arguments\n");
    try {
        io.printf("%d %d\n", 1);
    } catch (e) {
        println("refused: too few arguments");
    }
}
