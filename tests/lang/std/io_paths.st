package main;

use io;

fn main() {
    println(io.basename("/a/b/c.txt"));
    println(io.dirname("/a/b/c.txt"));
    println(io.extension("/a/b/c.txt"));
    println(io.hasExtension("x.md", ".md"));
    println(io.exists("/definitely/not/here"));
    when (io.readFile("/definitely/not/here")) {
        Ok(s) -> println("read");
        Err(e) -> println("read failed");
    }
}
