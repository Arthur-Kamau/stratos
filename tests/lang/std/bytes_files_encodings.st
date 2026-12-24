package main;

use strings;
use io;
use os;
use json;
use csv;
use base64;
use crypto;
use log;

fn main() {
    val bytes = strings.toBytes("hi!");
    println(bytes.length());
    println(strings.fromBytes(bytes));

    val dir = io.tempDir("stratos-test").unwrap();
    val path = io.pathJoin([dir, "notes.txt"]);
    val file = io.open(path, "w").unwrap();
    println(file.write("first\n").unwrap());
    file.writeLine("second");
    file.close();
    val reader = io.open(path, "r").unwrap();
    println(reader.readLine());
    println(reader.readLine());
    println(reader.readLine() == None);
    reader.close();
    val info = io.stat(path).unwrap();
    println(info.fileName);
    println(info.size);
    println(info.isDir);
    println(io.stat(io.pathJoin([dir, "nope"])).isErr());
    println(io.open(io.pathJoin([dir, "nope"]), "r").isErr());

    val jsonPath = io.pathJoin([dir, "data.json"]);
    json.writeToFile({"b": [1, 2], "a": "x"}, jsonPath).unwrap();
    println(json.parseFile(jsonPath).unwrap().get("b").unwrap().length());
    println(json.parseFile(io.pathJoin([dir, "nope.json"])).isErr());

    val csvPath = io.pathJoin([dir, "rows.csv"]);
    csv.writeFile(csvPath, [["name", "note"], ["ada", "a, b"]]).unwrap();
    val rows = csv.parseFile(csvPath).unwrap();
    println(rows.length());
    println(rows[1][1]);

    println(base64.encodeURL(strings.toBytes("??>>")));
    println(strings.fromBytes(base64.decodeURL("Pz8-Pg==").unwrap()));
    println(base64.encodeNoPad(strings.toBytes("a")));
    println(strings.fromBytes(base64.decodeNoPad("YQ").unwrap()));

    val key = crypto.pbkdf2("password", strings.toBytes("salt"), 1000, 32, "sha256");
    println(key.length());
    val iv = strings.toBytes("0123456789abcdef");
    val secret = crypto.aesEncrypt(strings.toBytes("attack at dawn"), key, iv);
    println(secret.length());
    println(strings.fromBytes(crypto.aesDecrypt(secret, key, iv)));

    println(os.platform() == os.Platform.LINUX || os.platform() != os.Platform.LINUX);
    println(os.totalMemory() >= 0);
    println(os.chdir(io.pathJoin([dir, "nope"])).isErr());
    log.setLevel(log.LogLevel.ERROR);
    log.info("not shown");
    io.removeDirAll(dir);
    println(io.exists(dir));
}
