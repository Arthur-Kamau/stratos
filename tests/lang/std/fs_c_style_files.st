package main;

use fs;
use io;

fn main() {
    val dir = io.tempDir("stratos-fs").unwrap();
    val path = io.join([dir, "out.txt"]);
    val file = fs.fopen(path, "w");
    println(fs.fputs("first\n", file));
    println(fs.fputs("second\n", file));
    println(fs.fclose(file));
    println(fs.fputs("after close\n", file));
    print(io.readFile(path).unwrap());
    println(fs.fopen(io.join([dir, "missing", "x.txt"]), "r") == None);
    io.removeDirAll(dir);
}
