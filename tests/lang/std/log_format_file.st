package main;

use log;
use io;

fn main() {
    val dir = io.tempDir("stratos-log").unwrap();
    val path = io.join([dir, "app.log"]);
    println(log.setFile(path).isOk());
    log.info("plain line");
    log.setFormat(log.LogFormat.JSON);
    log.warn("json \"line\"");
    log.setLevel(log.LogLevel.ERROR);
    log.info("below the level");

    val lines = io.readFile(path).unwrap().trim().split("\n");
    println(lines.length());
    println(lines[0].endsWith(" INFO plain line"));
    println(lines[1].contains("\"level\":\"WARN\",\"message\":\"json \\\"line\\\"\"}"));
    println(lines[1].startsWith("{\"time\":\""));
    println(log.setFile(io.join([dir, "no-such-dir", "x.log"])).isErr());
    io.removeDirAll(dir);
}
