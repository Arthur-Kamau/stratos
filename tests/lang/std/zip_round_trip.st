package main;

use zip;
use io;
use strings;

fn main() {
    val text = strings.repeat("stratos compresses repeated text. ", 200);
    val packed = zip.compress(text);
    println(packed.length() < text.length() / 10);
    println(zip.decompress(packed) == text);
    println(zip.decompress(zip.compress("")) == "");

    try {
        zip.decompress(strings.toBytes("this is not compressed data"));
        println("unreached");
    } catch (e) {
        println("rejected");
    }

    val dir = io.tempDir("stratos-zip").unwrap();
    val plain = io.pathJoin([dir, "notes.txt"]);
    val gz = io.pathJoin([dir, "notes.txt.gz"]);
    val back = io.pathJoin([dir, "back.txt"]);
    io.writeFile(plain, text);
    println(zip.compressFile(plain, gz).ok());
    println(io.stat(gz).unwrap().size < text.length() / 10);
    println(zip.decompressFile(gz, back).ok());
    println(io.readFile(back).unwrap() == text);
    println(zip.compressFile(io.pathJoin([dir, "missing.txt"]), gz).ok());
    io.removeDirAll(dir);
}
