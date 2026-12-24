package main;

use zip;
use io;

// Real .zip archives: create, list, extract, add to, remove from
fn main() {
    val dir = io.tempDir("stratos-archive").unwrap();
    val source = io.join([dir, "in"]);
    io.mkdirAll(io.join([source, "sub"]));
    io.writeFile(io.join([source, "a.txt"]), "hello hello hello hello hello hello hello hello");
    io.writeFile(io.join([source, "sub", "b.txt"]), "deep");
    io.writeFile(io.join([source, "empty.txt"]), "");
    val archive = io.join([dir, "out.zip"]);

    println(zip.compressDirectory(source, archive).isOk());
    println(zip.listArchive(archive).unwrap());

    val target = io.join([dir, "ex"]);
    println(zip.extractToDirectory(archive, target).isOk());
    println(io.readFile(io.join([target, "a.txt"])).unwrap());
    println(io.readFile(io.join([target, "sub", "b.txt"])).unwrap());
    println(io.readFile(io.join([target, "empty.txt"])).unwrap() == "");

    // A file given by an absolute path is stored under its last part
    val extra = io.join([dir, "extra.txt"]);
    io.writeFile(extra, "added later");
    println(zip.addToArchive(archive, extra).isOk());
    println(zip.listArchive(archive).unwrap());
    io.writeFile(extra, "replaced");
    println(zip.addToArchive(archive, extra).isOk());
    println(zip.listArchive(archive).unwrap().length());

    println(zip.removeFromArchive(archive, "sub").isOk());
    println(zip.removeFromArchive(archive, "a.txt").isOk());
    println(zip.removeFromArchive(archive, "not-there.txt").isErr());
    println(zip.listArchive(archive).unwrap());

    val again = io.join([dir, "ex2"]);
    println(zip.extractArchive(archive, again).isOk());
    println(io.readFile(io.join([again, "extra.txt"])).unwrap());
    println(io.exists(io.join([again, "a.txt"])));

    println(zip.createArchive(io.join([dir, "one.zip"]), [extra]).isOk());
    println(zip.listArchive(io.join([dir, "one.zip"])).unwrap());
    println(zip.createArchive(io.join([dir, "bad.zip"]), [io.join([dir, "missing.txt"])]).isErr());
    println(zip.listArchive(extra).isErr());
    println(zip.listArchive(io.join([dir, "missing.zip"])).isErr());
    io.removeDirAll(dir);
}
