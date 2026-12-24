---
title: Standard Library
description: Complete reference for Stratos standard library modules
---

# Standard Library Reference

Stratos comes with a comprehensive standard library covering common programming needs. All modules are written in Stratos and C++ for optimal performance.

> **Full API Documentation:** For a complete list of all packages and functions, see the [Standard Library API](/stdlib/).

## Module Overview



---
---

## strings

String manipulation and utilities.

### Import

```stratos
use strings;
```

### Case Conversion

```stratos-api
strings.toUpper(s: string) string
strings.toLower(s: string) string
strings.toTitle(s: string) string
```

### Trimming

```stratos-api
strings.trim(s: string) string
strings.trimLeft(s: string) string
strings.trimRight(s: string) string
strings.trimPrefix(s: string, prefix: string) string
strings.trimSuffix(s: string, suffix: string) string
```

### Splitting & Joining

```stratos-api
strings.split(s: string, separator: string) Array<string>
strings.join(parts: Array<string>, separator: string) string
```

### Searching

```stratos-api
strings.contains(s: string, substr: string) bool
strings.indexOf(s: string, substr: string) int
strings.lastIndexOf(s: string, substr: string) int
strings.startsWith(s: string, prefix: string) bool
strings.endsWith(s: string, suffix: string) bool
strings.count(s: string, substr: string) int
```

### Replacement

```stratos-api
strings.replace(s: string, old: string, new: string) string       // every occurrence
strings.replaceAll(s: string, old: string, new: string) string    // every occurrence
strings.replaceFirst(s: string, old: string, new: string) string  // the first occurrence only
strings.toBytes(s: string) Array<byte>
strings.fromBytes(bytes: Array<byte>) string
```

### Extraction

```stratos-api
strings.substring(s: string, start: int, end: int) string
strings.charAt(s: string, index: int) string
```

### Formatting

```stratos-api
strings.repeat(s: string, count: int) string
strings.padLeft(s: string, length: int, pad: string) string
strings.padRight(s: string, length: int, pad: string) string
```

### Utility

```stratos-api
strings.length(s: string) int
strings.isEmpty(s: string) bool
strings.isBlank(s: string) bool
strings.reverse(s: string) string
strings.compare(a: string, b: string) int
strings.equals(a: string, b: string) bool
strings.equalsIgnoreCase(a: string, b: string) bool
```

### Example

```stratos
use strings;

fn main() {
    val text = "  Hello, Stratos!  ";

    // Trimming
    val cleaned = strings.trim(text);
    println(cleaned);  // "Hello, Stratos!"

    // Case conversion
    val upper = strings.toUpper(cleaned);
    println(upper);  // "HELLO, STRATOS!"

    // Splitting
    val parts = strings.split("apple,banana,orange", ",");
    for fruit in parts {
        println(fruit);
    }

    // Searching
    if (strings.contains(cleaned, "Stratos")) {
        val index = strings.indexOf(cleaned, "Stratos");
        println("Found at position: " + index);
    }

    // Formatting
    val padded = strings.padLeft("42", 5, "0");
    println(padded);  // "00042"
}
```

---
---

## io

Input/output operations for files and streams.

### Import

```stratos
use io;
```

### File Operations

```stratos-api
io.readFile(path: string) Result<string, Error>
io.writeFile(path: string, content: string) Result<bool, Error>
io.appendFile(path: string, content: string) Result<bool, Error>
io.readLines(path: string) Array<string>
io.exists(path: string) bool
io.remove(path: string) Result<bool, Error>
```

Functions that can fail return a `Result`. Handle it with `when`, test it with `isOk()` / `isErr()`, take a fallback with `unwrapOr(default)`, or call `unwrap()` when a failure should stop the program.

### File Handles, Temporary Files and File Information

```stratos-api
io.open(path: string, mode: string) Result<File, Error>   // mode "r", "w" or "a"
io.create(path: string) Result<File, Error>
io.tempFile(prefix: string) Result<File, Error>
io.tempDir(prefix: string) Result<string, Error>          // path of a new directory
io.stat(path: string) Result<FileInfo, Error>             // fileName, size, isDir, ...
io.pathJoin(parts: Array<string>) string
io.removeDirAll(path: string)
```

```stratos
package main;

use io;

fn main() {
    val dir = io.tempDir("stratos-demo").unwrap();   // a new, empty directory
    val path = io.pathJoin([dir, "notes.txt"]);

    // Write through a File handle
    val file = io.open(path, "w").unwrap();
    file.write("first\n");
    file.writeLine("second");
    file.close();

    // Read it back line by line; readLine() gives None at the end
    val reader = io.open(path, "r").unwrap();
    println(reader.readLine());           // first
    println(reader.readLine());           // second
    println(reader.readLine() == None);   // true
    reader.close();

    val info = io.stat(path).unwrap();
    println(info.fileName);               // notes.txt
    println(info.size);                   // 13
    println(info.isDir);                  // false

    // Opening a file that does not exist gives an Err
    println(io.open(io.pathJoin([dir, "missing.txt"]), "r").isErr());  // true

    io.removeDirAll(dir);
}
```

### Example

```stratos
use io;

fn main() {
    val filename = "data.txt";

    // Write to file
    val written = io.writeFile(filename, "Hello, Stratos!");
    when (written) {
        Ok(_) -> println("File written successfully");
        Err(error) -> println("Write failed: " + error.message);
    }

    // Read from file
    if (io.exists(filename)) {
        val content = io.readFile(filename);
        when (content) {
            Ok(text) -> println(text);  // Hello, Stratos!
            Err(error) -> println("Read failed: " + error.message);
        }
    }

    // Append to file
    io.appendFile(filename, "\nNew line");
    println(io.readLines(filename));  // ["Hello, Stratos!", "New line"]

    io.remove(filename);
}
```

---
---

## encoding

### encoding/json

JSON encoding and decoding.

```stratos
use json;

class User {
    pub var name: string;
    pub var age: int;

    constructor(name: string, age: int) {
        this.name = name;
        this.age = age;
    }
}

fn main() {
    // Encode to JSON
    val jsonStr = json.jsonStringify(User("Alice", 30));
    println(jsonStr);  // {"age": 30, "name": "Alice"}

    println(json.jsonStringify([1, 2, 3]));  // [1, 2, 3]

    // Maps encode with their keys in sorted order
    println(json.jsonStringify({"name": "ada", "tags": ["x", "y"]}));  // {"name": "ada", "tags": ["x", "y"]}

    // Decode from JSON into an object of the same class as the prototype
    val parsed = json.jsonUnmarshal("{\"name\": \"Zed\", \"age\": 4}", User("", 0));
    println(parsed.name);  // Zed
}
```

`json.jsonParse` builds a tree of `JsonValue` nodes with accessors for reading it:

```stratos
package main;

use json;

fn main() {
    val doc = json.jsonParse("{\"name\": \"Ada\", \"tags\": [\"a\", \"b\"], \"address\": {\"city\": \"London\", \"zip\": 123}}");

    println(doc.isObject());                           // true
    println(doc.keys());                               // ["address", "name", "tags"]
    println(doc.get("name").unwrap().asString());      // Ada

    val tags = doc.get("tags").unwrap();
    println(tags.length());                            // 2
    println(tags.getAt(1).unwrap().asString());        // b

    // get() returns an Optional, so ?. chains through nested objects
    println(doc.get("address")?.get("zip")?.asInt());  // 123
    println(doc.get("missing") == None);               // true

    // Back to text (keys are written in sorted order)
    println(json.jsonStringify(doc));

    // Invalid JSON is an error you can catch
    try {
        json.jsonParse("{\"a\": [1, 2");
    } catch (e) {
        println(e.message);  // Invalid JSON at position 11: expected ',' or ']'
    }
}
```

`json.parseFile(path)` and `json.writeToFile(value, path)` read and write JSON files and return a `Result`.

`json.newEncoder(indent, sortKeys)` and `json.newDecoder(allowComments, allowTrailingCommas)` give configurable objects with `encode` / `encodeToFile` and `decode` / `decodeFromFile`; an example is in the CSV section below. There is no `json.encode` / `json.decode`: a call to either is a compile error.

### encoding/base64

Base64 encoding and decoding.

```stratos
use base64;
use strings;

fn main() {
    val original = "Hello, Stratos!";

    // Encode
    val encoded = base64.encodeString(original);
    println(encoded);  // SGVsbG8sIFN0cmF0b3Mh

    // Decode (returns a Result)
    val decoded = base64.decodeString(encoded);
    println(decoded.unwrap());  // Hello, Stratos!

    // URL-safe alphabet and unpadded output work on bytes
    println(base64.encodeURL(strings.toBytes("??>>")));                 // Pz8-Pg==
    println(strings.fromBytes(base64.decodeURL("Pz8-Pg==").unwrap()));  // ??>>
    println(base64.encodeNoPad(strings.toBytes("a")));                  // YQ
}
```

### encoding/csv

CSV parsing and generation.

```stratos
use csv;

fn main() {
    val csvData = "name,age,city\nAlice,30,NYC\nBob,25,LA";

    // Parse CSV: a Result holding an array of rows, each an array of strings
    val rows = csv.parse(csvData).unwrap();
    println(rows.length());  // 3

    for row in rows {
        println(row[0]);  // name, Alice, Bob (one per line)
    }

    // Turn rows back into CSV text
    println(csv.stringify(rows));

    // Fields with commas, quotes or line breaks are quoted (RFC 4180)
    println(csv.stringify([["ada", "a, b"], ["bob", "said \"hi\""]]));
    // ada,"a, b"
    // bob,"said ""hi"""
}
```

`csv.parseFile(path)` and `csv.writeFile(path, rows)` do the same with files and return a `Result`. `csv.parseTSV(text)` reads tab-separated text.

For other delimiters and options there are reader and writer objects, and likewise an encoder and a decoder for JSON:

```stratos
package main;

use csv;
use json;

fn main() {
    // A reader with its own delimiter and options
    val reader = csv.newReader(";");
    reader.comment = "#";
    reader.trimLeadingSpace = true;
    println(reader.read("# heading\na;  b\n1;2\n").unwrap());   // [["a", "b"], ["1", "2"]]

    val writer = csv.newWriter(",");
    println(writer.writeRecord(["plain", "with,comma"]));       // plain,"with,comma"

    // Encoder: indentation and sorted keys
    val pretty = json.newEncoder("  ", true);
    println(pretty.encode({"b": [1, 2], "a": "x"}));

    // Decoder: optionally allow comments and trailing commas
    val strict = json.newDecoder(false, false);
    println(strict.decode("{\"a\": 1,}").isErr());              // true

    val relaxed = json.newDecoder(true, true);
    val value = relaxed.decode("{ \"a\": [1, 2,], // note\n }").unwrap();
    println(value.get("a").unwrap().length());                  // 2
}
```

---
---

## async

Asynchronous programming primitives for non-blocking operations.

### Import

```stratos
use async;
```

### Async Functions

```stratos
use async;

async fn fetchData(id: int) string {
    await async.delay(100);  // stands in for a slow operation
    return "record " + id;
}

async fn main() {
    val data = await fetchData(7);
    println(data);  // record 7
}
```

### Helpers

```stratos-api
async.delay(ms: int) void
async.delayValue(ms: int, value: T) Future<T>
async.sequence2(task1: Function, task2: Function) Future<bool>
async.sequence3(task1: Function, task2: Function, task3: Function) Future<bool>
async.parallel2(task1: Function, task2: Function) Future<bool>
async.parallel3(task1: Function, task2: Function, task3: Function) Future<bool>
async.delayThen(delayMs: int, task: Function) Future<bool>
async.repeatWithDelay(task: Function, count: int, delayMs: int) Future<int>
async.retryWithBackoff(task: Function, maxAttempts: int, initialDelayMs: int) Future<bool>
async.withMinDuration(task: Function, minMs: int) Future<bool>
```

Calling an `async` function returns a `Future`; tasks interleave while they wait.

```stratos-api
async.all(futures: Array<Future<T>>) Future<Array<T>>   // every result, in order
async.race(futures: Array<Future<T>>) Future<T>         // the first result
async.timeout(future: Future<T>, ms: int) Future<T>     // error "Timed out after N ms"
future.then(fn) Future        // transform the result
future.catch(fn) Future       // recover from an error
future.isDone() bool
```

See the [async guide](/guide/async) for examples.

### Example

```stratos
use async;

class User {
    pub var id: int;
    pub var name: string;

    constructor(id: int, name: string) {
        this.id = id;
        this.name = name;
    }
}

async fn fetchUser(id: int) User {
    await async.delay(100);  // Simulate network delay
    return User(id, "User" + id);
}

async fn main() {
    println("Fetching users...");

    val first = await fetchUser(1);
    val second = await fetchUser(2);
    val third = await fetchUser(3);

    println("Loaded: " + first.name);   // Loaded: User1
    println("Loaded: " + second.name);  // Loaded: User2
    println("Loaded: " + third.name);   // Loaded: User3
}
```

---
---

## crypto

Cryptographic functions for security operations.

### Import

```stratos
use crypto;
```

### Hashing

```stratos-api
crypto.sha256String(s: string) string
crypto.sha512String(s: string) string
crypto.sha1String(s: string) string
crypto.md5String(s: string) string
```

### Random

```stratos-api
crypto.randomBytes(length: int) Array<byte>
crypto.randomHex(length: int) string
crypto.randomBase64(length: int) string     // Base64 text encoding `length` random bytes
crypto.uuid() string                       // Generate UUID v4
```

### Incremental Hashing and HMAC

```stratos-api
crypto.newHash(algorithm: string) Hash                    // "md5", "sha1", "sha256", "sha512"
crypto.newHMAC(algorithm: string, key: Array<byte>) Hash
hash.update(bytes: Array<byte>) Hash
hash.updateString(s: string) Hash
hash.digest() Array<byte>
hash.digestHex() string
```

### Encryption (Symmetric) and Key Derivation

```stratos-api
crypto.aesEncrypt(plaintext: Array<byte>, key: Array<byte>, iv: Array<byte>) Array<byte>
crypto.aesDecrypt(ciphertext: Array<byte>, key: Array<byte>, iv: Array<byte>) Array<byte>
crypto.pbkdf2(password: string, salt: Array<byte>, iterations: int, keyLength: int, algorithm: string) Array<byte>
```

```stratos
package main;

use crypto;
use strings;

fn main() {
    // Incremental hashing
    val h = crypto.newHash("sha256");
    h.updateString("hello ");
    h.updateString("world");
    println(h.digestHex() == crypto.sha256String("hello world"));  // true

    // HMAC
    val mac = crypto.newHMAC("sha256", strings.toBytes("key"));
    mac.update(strings.toBytes("message"));
    println(mac.digestHex().length());   // 64

    // Derive a 32-byte key from a password, then encrypt with AES
    val key = crypto.pbkdf2("password", strings.toBytes("salt"), 1000, 32, "sha256");
    val iv = strings.toBytes("0123456789abcdef");   // 16 bytes

    val secret = crypto.aesEncrypt(strings.toBytes("attack at dawn"), key, iv);
    println(secret.length());                                        // 16
    println(strings.fromBytes(crypto.aesDecrypt(secret, key, iv)));  // attack at dawn
}
```

### Password Hashing

```stratos-api
crypto.hashPassword(password: string) string
crypto.verifyPassword(password: string, hash: string) bool
```

### Ciphers and RSA

```stratos-api
crypto.newCipher(algorithm: string, key: Array<byte>, iv: Array<byte>) Cipher   // e.g. "aes-256-cbc", "aes-128-ctr"
cipher.encrypt(data: Array<byte>) Array<byte>
cipher.decrypt(data: Array<byte>) Array<byte>
cipher.encryptString(text: string) string      // Base64 text
cipher.decryptString(text: string) string
crypto.generateRSAKeyPair(bits: int) KeyPair   // publicKey and privateKey, PEM bytes
crypto.rsaEncrypt(data: Array<byte>, publicKey: Array<byte>) Array<byte>
crypto.rsaDecrypt(data: Array<byte>, privateKey: Array<byte>) Array<byte>
crypto.rsaSign(data: Array<byte>, privateKey: Array<byte>) Array<byte>
crypto.rsaVerify(data: Array<byte>, signature: Array<byte>, publicKey: Array<byte>) bool
```

A key of the wrong length or an unknown algorithm name makes `newCipher` throw.

```stratos
package main;

use crypto;
use strings;

fn main() {
    // Password hashing: a new salt every time, so two hashes of one password differ
    val hash = crypto.hashPassword("s3cret");
    println(crypto.verifyPassword("s3cret", hash));   // true
    println(crypto.verifyPassword("wrong", hash));    // false

    // A cipher object: algorithm, key, IV
    val key = strings.toBytes("0123456789abcdef0123456789abcdef");   // 32 bytes for aes-256
    val iv = strings.toBytes("0123456789abcdef");
    val cipher = crypto.newCipher("aes-256-cbc", key, iv);
    val sealed = cipher.encryptString("hello, cipher");
    println(sealed);                                  // ikfvUMmfl79raj4zXMgweQ==
    println(cipher.decryptString(sealed));            // hello, cipher

    // RSA: encrypt with the public key, sign with the private key
    val keys = crypto.generateRSAKeyPair(2048);
    val message = strings.toBytes("attack at dawn");

    val secret = crypto.rsaEncrypt(message, keys.publicKey);
    println(strings.fromBytes(crypto.rsaDecrypt(secret, keys.privateKey)));   // attack at dawn

    val signature = crypto.rsaSign(message, keys.privateKey);
    println(crypto.rsaVerify(message, signature, keys.publicKey));            // true
}
```

### Example

```stratos
use crypto;
use log;

fn main() {
    // Hash data
    val data = "Hello, Stratos!";
    val hash = crypto.sha256String(data);
    log.info("SHA-256: " + hash);

    // Generate random values
    val uuid = crypto.uuid();
    log.info("UUID: " + uuid);

    val token = crypto.randomHex(16);
    log.info("Random token: " + token);

}
```

---
---

## os

Operating system interface for file system, processes, and environment.

::: tip Turning process execution off
Set `STRATOS_NO_EXEC=1` in the environment to stop a program from starting other programs. `os.exec`, `os.execWithOutput`, `os.spawn`, `os.system` and `os.signal` then fail with `os.exec is disabled: running other programs is turned off (STRATOS_NO_EXEC=1)`.
:::

### Import

```stratos
use os;
```

### File System

```stratos-api
// File operations live in the `io` module (use io;)
io.readFile(path: string) Result<string, Error>
io.writeFile(path: string, content: string) Result<bool, Error>
io.appendFile(path: string, content: string) Result<bool, Error>
io.remove(path: string) Result<bool, Error>
io.exists(path: string) bool
io.isFile(path: string) bool
io.isDirectory(path: string) bool
io.mkdir(path: string) Result<bool, Error>
io.mkdirAll(path: string) Result<bool, Error>    // Create with parents
io.readDir(path: string) Result<Array<FileInfo>, Error>
io.rename(oldPath: string, newPath: string) Result<bool, Error>
io.copy(src: string, dest: string) Result<bool, Error>
```

### Process Management

```stratos-api
os.exec(command: string, args: Array<string>) Result<int, Error>
os.execWithOutput(command: string, args: Array<string>) Result<string, Error>
os.spawn(command: string, args: Array<string>) Result<Process, Error>
os.system(command: string) int            // run a shell command line, gives its exit status
os.exit(code: int) void
os.abort() void
os.getpid() int
os.args() Array<string>                   // arguments given after `--`: stratos run app.st -- a b
os.signal(sig: int, handler: Function) void
```

### Environment

```stratos-api
os.getenv(name: string) string              // "" when the variable is not set
os.getEnvOr(name: string, defaultValue: string) string
os.hasEnv(name: string) bool
os.setenv(name: string, value: string) void
os.environ() Map<string, string>
os.getcwd() string                          // Current working directory
os.chdir(path: string) Result<void, Error>  // Change directory
os.homedir() string
os.tmpdir() string
```

### Platform Info

```stratos-api
os.platform() Platform     // compare with os.Platform.LINUX, DARWIN, WINDOWS, BSD, UNKNOWN
os.arch() Arch             // compare with os.Arch.AMD64, ARM64, X86, ARM, UNKNOWN
os.hostname() string
os.totalMemory() int
os.freeMemory() int
```

### Example

```stratos
use os;

fn main() {
    // Environment variables
    os.setenv("APP_MODE", "test");
    println(os.getenv("APP_MODE"));              // test
    println(os.hasEnv("APP_MODE"));              // true
    println(os.getEnvOr("APP_REGION", "local")); // local (when APP_REGION is not set)

    // Process and directories
    println(os.getpid() > 0);                    // true
    println(os.getcwd().length() > 0);           // true
    println(os.hostname().length() > 0);         // true
    println(os.platform() == os.Platform.LINUX); // true on Linux
    println(os.totalMemory() > 0);               // true

    os.exit(0);                                  // End the program with a status code
}
```

Running other programs:

```stratos
package main;

use os;

fn main() {
    println(os.args());   // ["one", "two"] for: stratos run app.st -- one two

    // Run a program and wait for its exit status
    println(os.exec("true", []).unwrap());                                    // 0

    // Capture what it prints
    println(os.execWithOutput("echo", ["hello", "world"]).unwrap().trim());   // hello world

    // A program that cannot be started gives an Err
    println(os.exec("no-such-program", []).isErr());                          // true

    // Run a shell command line; the result is its exit status
    println(os.system("exit 3"));                                             // 3

    // Start a child process and wait for it later
    val child = os.spawn("sleep", ["0"]).unwrap();
    println(child.wait());                                                    // 0
}
```

---

## time

Dates, times, durations and timers.

```stratos
use time;
```

```stratos-api
time.now() Time
time.date(year: int, month: int, day: int) Time
time.dateTime(year: int, month: int, day: int, hour: int, minute: int, second: int) Time
time.unix(seconds: int) Time
time.parse(value: string, layout: string) Result<Time, Error>
time.milliseconds(n), time.seconds(n), time.minutes(n), time.hours(n), time.days(n)   // Duration
time.sleep(ms or Duration) void
time.after(ms or Duration) Channel<Time>      // for select timeouts
time.newTimer(duration: Duration) Timer       // fires once; stop(), reset()
time.newTicker(interval: Duration) Ticker     // fires repeatedly; stop()
time.isLeapYear(year: int) bool
time.daysInMonth(year: int, month: int) int
```

A `Time` has `year()`, `month()`, `day()`, `hour()`, `minute()`, `second()`, `unix()`, `format(layout)`, `add(duration)`, `sub(time)`, `before(time)` and `after(time)`. A `Duration` has `getHours()`, `getMinutes()`, `getSeconds()` and `getMilliseconds()`. Layouts are the constants `time.DateTime`, `time.DateOnly`, `time.RFC3339`, or a Go-style reference layout such as `"Mon Jan _2 2006 03:04PM"`.

```stratos
package main;

use time;

fn main() {
    val t = time.dateTime(2024, 2, 29, 13, 5, 9);
    println(t.year());                      // 2024
    println(t.format(time.DateTime));       // 2024-02-29 13:05:09
    println(t.format(time.RFC3339));        // 2024-02-29T13:05:09Z
    println(t.unix());                      // 1709211909

    // Durations and arithmetic
    val later = t.add(time.hours(12));
    println(later.format(time.DateOnly));   // 2024-03-01
    println(later.after(t));                // true
    println(later.sub(t).getHours());       // 12
    println(time.seconds(90).getMinutes()); // 1.5

    // Parsing returns a Result
    val parsed = time.parse("2023-07-04 08:30:00", time.DateTime);
    println(parsed.unwrap().format(time.DateOnly));           // 2023-07-04
    println(time.parse("not a date", time.DateOnly).isErr()); // true

    // Calendar helpers
    println(time.isLeapYear(2024));         // true
    println(time.daysInMonth(2023, 2));     // 28

    // Measuring elapsed time
    val start = time.now();
    time.sleep(20);                         // milliseconds, or a Duration
    println(time.now().sub(start).getMilliseconds() >= 20);   // true
}
```

### Timers and Tickers

A `Timer` fires once and a `Ticker` repeatedly. Both can be used directly as a `select` case, or read through their `channel`:

```stratos
use time;

fn main() {
    val ticker = time.newTicker(time.milliseconds(20));
    val stop = time.newTimer(time.milliseconds(90));

    var ticks = 0;
    var running = true;
    while running {
        select {
            case t <- ticker:
                ticks++;
            case t <- stop:
                running = false;
        }
    }
    ticker.stop();
    println(ticks >= 3);   // true
}
```

Layout strings also accept the unpadded tokens: `t.format("2006-1-2 3:4:5")` gives `2024-3-5 9:7:2`.

---

## zip

Compression.

```stratos-api
zip.compress(data: string) Array<byte>
zip.decompress(compressed: Array<byte>) string
zip.compressFile(inputPath: string, outputPath: string) Result<void, Error>
zip.decompressFile(inputPath: string, outputPath: string) Result<void, Error>
```

```stratos
use zip;
use strings;

fn main() {
    val text = strings.repeat("stratos compresses repeated text. ", 200);

    val packed = zip.compress(text);
    println(packed.length() < text.length() / 10);   // true
    println(zip.decompress(packed) == text);         // true
}
```

### Archives

```stratos-api
zip.createArchive(archivePath: string, files: Array<string>) Result<void, Error>
zip.archiveDirectory(dirPath: string, archivePath: string) Result<void, Error>
zip.extractArchive(archivePath: string, targetDir: string) Result<void, Error>
zip.listArchive(archivePath: string) Result<Array<string>, Error>
zip.addToArchive(archivePath: string, file: string) Result<void, Error>
zip.removeFromArchive(archivePath: string, entry: string) Result<void, Error>
```

```stratos
package main;

use zip;
use io;

fn main() {
    val dir = io.tempDir("stratos-archive").unwrap();
    val source = io.join([dir, "in"]);
    io.mkdirAll(io.join([source, "sub"]));
    io.writeFile(io.join([source, "a.txt"]), "hello");
    io.writeFile(io.join([source, "sub", "b.txt"]), "deep");

    // Pack a directory, look inside, unpack it somewhere else
    val archive = io.join([dir, "out.zip"]);
    println(zip.archiveDirectory(source, archive).isOk());      // true
    println(zip.listArchive(archive).unwrap());                 // ["a.txt", "sub/", "sub/b.txt"]

    val target = io.join([dir, "ex"]);
    println(zip.extractArchive(archive, target).isOk());        // true
    println(io.readFile(io.join([target, "sub", "b.txt"])).unwrap());   // deep

    // Add and remove entries
    val extra = io.join([dir, "extra.txt"]);
    io.writeFile(extra, "added later");
    zip.addToArchive(archive, extra);
    zip.removeFromArchive(archive, "a.txt");
    println(zip.listArchive(archive).unwrap());                 // ["sub/", "sub/b.txt", "extra.txt"]

    // An archive from a list of files
    println(zip.createArchive(io.join([dir, "one.zip"]), [extra]).isOk());   // true

    io.removeDirAll(dir);
}
```

::: info Limits
Archives are ordinary `.zip` files with stored or deflated entries. zip64 (more than 65535 entries, or files and archives over 4 GB) and encrypted entries are not supported; such an archive gives an `Err`.
:::

---

## collections

`List`, `Set`, `Queue` and `Stack` objects. Unlike the built-in arrays and maps, which are values, these are shared when assigned or passed to a function. Besides the functions below they can be constructed by name: `List<int>()`, `Set<int>()`, `Queue<string>()`, `Stack<int>()`.

```stratos
package main;

use collections;

fn main() {
    // List: an object with methods (shared, not copied, when passed on)
    val list = collections.listOf([3, 1, 2]);
    list.add(5);
    println(list.length());                                          // 4
    println(list.map(fn(x: int) int => x * 2).toArray());            // [6, 2, 4, 10]
    println(list.filter(fn(x: int) bool => x > 2).toArray());        // [3, 5]
    println(list.sort(fn(a: int, b: int) int => a - b).toArray());   // [1, 2, 3, 5]
    println(list.find(fn(x: int) bool => x == 5));                   // Some(5)
    println(list.contains(2));                                       // true

    // Set: no duplicates
    val set = collections.setOf([1, 1, 2]);
    println(set.length());                                           // 2
    println(set.add(2));                                             // false (already there)
    println(set.union(collections.setOf([3, 4])).toArray());         // [1, 2, 3, 4]

    // Queue: first in, first out
    val queue = collections.newQueue<string>();
    queue.enqueue("first");
    queue.enqueue("second");
    println(queue.dequeue());                                        // Some("first")
    println(queue.length());                                         // 1

    // Stack: last in, first out
    val stack = collections.newStack<int>();
    stack.push(1);
    stack.push(2);
    println(stack.peek());                                           // Some(2)
    println(stack.pop());                                            // Some(2)
    println(stack.pop());                                            // Some(1)
    println(stack.pop());                                            // None
}
```

---

## concurrent

Goroutines, channels, `WaitGroup`, `Mutex`, `Semaphore`, `Once` and `RWMutex` are covered in the [Concurrency guide](/guide/concurrency). For a shared counter there is `AtomicInt`:

```stratos
package main;

use concurrent;

fn main() {
    val counter = concurrent.newAtomicInt(0);
    val wg = concurrent.newWaitGroup();

    for i in 0..8 {
        wg.add(1);
        go fn() {
            for j in 0..250 {
                counter.add(1);     // no mutex needed
            }
            wg.done();
        };
    }
    wg.wait();

    println(counter.load());                    // 2000
    println(counter.compareAndSwap(2000, 0));   // true
    counter.store(9);
    println(counter.load());                    // 9
}
```

---

## log

```stratos-api
log.debug(message), log.info(message), log.warn(message), log.error(message)
log.setLevel(level: LogLevel)       // log.LogLevel.DEBUG, INFO, WARN, ERROR
log.setFormat(format: LogFormat)    // log.LogFormat.JSON for one JSON object per line
log.setFile(path: string) Result    // write log lines to a file
```

```stratos
package main;

use log;
use io;

fn main() {
    io.printf("%d items, %.2f each, [%5s]\n", 3, 2.5, "ab");   // 3 items, 2.50 each, [   ab]

    val dir = io.tempDir("stratos-log").unwrap();
    val path = io.join([dir, "app.log"]);

    log.setFile(path);                      // log lines go to this file
    log.info("plain line");
    log.setFormat(log.LogFormat.JSON);      // one JSON object per line
    log.warn("as json");
    log.setLevel(log.LogLevel.ERROR);       // INFO and WARN are now dropped
    log.info("not written");

    val lines = io.readFile(path).unwrap().trim().split("\n");
    println(lines.length());                              // 2
    println(lines[0].endsWith(" INFO plain line"));       // true
    println(lines[1].contains("\"level\":\"WARN\""));     // true

    io.removeDirAll(dir);
}
```

`io.printf` takes C-style specifiers (`%d`, `%5.2f`, `%-6s`, `%x`, `%%`) as well as `{}` placeholders, and throws when there are fewer arguments than specifiers.

---

## net and http

TCP and UDP sockets, name lookup, an HTTP server with a router, and an HTTP client.

```stratos-api
net.listenTCP(host: string, port: int) Result<Listener, Error>    // port 0: the system picks one (listener.port)
net.dialTCP(host: string, port: int) Result<Conn, Error>
net.listen(network: string, address: string) Result<Listener, Error>   // net.listen("tcp", "127.0.0.1:0")
net.dial(network: string, address: string) Result<Conn, Error>
net.listenUDP(host: string, port: int), net.dialUDP(host: string, port: int)
net.parseIP(text: string) Result<IP, Error>
net.lookupHost(name: string) Result<Array<string>, Error>
http.newRouter() Router             // router.get/post(path, handler), router.use(middleware)
http.newServer(router) Server       // server.listenAndServe(host, port), server.port, server.close()
http.newClient(timeoutMs: int) Client   // client.get(url), client.post(url, body): Futures
http.parseURL(text: string) Result<URL, Error>
http.parseRequest(text: string) Result<Request, Error>
http.buildResponse(response: Response) string
```

A TCP echo over the loopback interface:

```stratos
package main;

use net;

fn main() {
    // Port 0 asks the system for a free port
    val listener = net.listenTCP("127.0.0.1", 0).unwrap();
    println("listening on port ${listener.port}");

    go fn() {
        val conn = listener.accept().unwrap();
        val text = conn.readString(100);
        conn.writeString("echo:" + text);
        conn.close();
    };

    val conn = net.dialTCP("127.0.0.1", listener.port).unwrap();
    conn.writeString("ping");
    println(conn.readString(100));   // echo:ping
    conn.close();
    listener.close();
}
```

An HTTP server with middleware, and a client calling it:

```stratos
package main;

use http;
use time;

fn main() {
    val router = http.newRouter();

    // Middleware: what comes after next() runs after the route handler
    router.use(fn(req: http.Request, res: http.Response, next: any) {
        println("before " + req.path);
        next();
        println("after, status ${res.statusCode}");
        res.setHeader("X-Served-By", "stratos");
    });

    router.get("/hi", fn(req: http.Request, res: http.Response) {
        res.setStatus(201);
        res.send("hello " + req.queryParam("name"));
    });

    val server = http.newServer(router);

    // Port 0 picks a free port; server.port says which one
    go fn() { server.listenAndServe("127.0.0.1", 0); };
    while !server.running {
        time.sleep(time.milliseconds(2));
    }

    val client = http.newClient(5000);   // timeout in milliseconds; http:// only
    val response = client.get("http://127.0.0.1:${server.port}/hi?name=bob").await();
    println(response.statusCode);               // 201
    println(response.body);                     // hello bob
    println(response.headers["X-Served-By"]);   // stratos

    server.close();
}
```

A middleware that does not call `next()` (for example after `res.sendStatus(403)`) stops the request: the route handler does not run, and the code after `next()` in the outer middlewares still does.

The parsing and formatting helpers need no network:

```stratos
package main;

use http;
use net;

fn main() {
    val url = http.parseURL("https://example.com:8443/a/b?x=1&y=2#top").unwrap();
    println("${url.scheme} ${url.host} ${url.port} ${url.path} ${url.query}");   // https example.com 8443 /a/b x=1&y=2

    val request = http.parseRequest("POST /items?kind=new HTTP/1.1\r\nHost: example.com\r\n\r\nthe body").unwrap();
    println(request.method);               // POST
    println(request.path);                 // /items
    println(request.queryParam("kind"));   // new
    println(request.header("host"));       // example.com
    println(request.body);                 // the body

    val response = http.Response();
    response.statusCode = 404;
    response.headers = {"Content-Type": "text/plain"};
    response.body = "missing";
    println(http.buildResponse(response).split("\r\n")[0]);   // HTTP/1.1 404 Not Found

    val ip = net.parseIP("192.168.1.10").unwrap();
    println(ip.isIPv4());                  // true
    println(net.parseIP("300.1.1.1").isErr());   // true
}
```

::: info Limits
Sockets and name lookup are IPv4 only (`net.parseIP` also recognises IPv6 text). The HTTP client speaks `http://` only, not `https://`. Setting `STRATOS_NO_NET=1` turns all of this off: sockets, lookups, database connections, WebSocket and the DevTools server then fail with `net.dial is disabled: network access is turned off (STRATOS_NO_NET=1)`.
:::

---

## testing

Testing framework for unit tests and assertions.

### Import

```stratos
use testing;
```

### Test Functions

```stratos-api
testing.describe(suiteName: string, suiteBody: Function) void
testing.it(testName: string, testBody: Function) void
testing.skip(testName: string, testBody: Function) void
testing.beforeEach(action: Function) void
testing.afterEach(action: Function) void
testing.beforeAll(action: Function) void
testing.afterAll(action: Function) void
```

### Assertions

```stratos-api
testing.assertEqual(actual: any, expected: any) void
testing.assertNotEqual(actual: any, expected: any) void
testing.assertTrue(value: bool) void
testing.assertFalse(value: bool) void
testing.toBe(actual: any, expected: any) void
testing.toEqual(actual: any, expected: any) void
testing.toNotBe(actual: any, expected: any) void
```

### Results

```stratos-api
testing.printSummary() void
testing.getPassedCount() int
testing.getFailedCount() int
testing.getSkippedCount() int
testing.resetTests() void
```

::: warning Not available
There is no chained assertion style (`testing.expect(x).toBe(y)`, `.toContain`, `.toThrow`) and no `testing.mock`. Use the assertion functions above.
:::

### Example

```stratos
use testing;

fn add(a: int, b: int) int {
    return a + b;
}

fn main() {
    testing.describe("Math Operations", () => {
        testing.it("should add two numbers", () => {
            testing.assertEqual(add(2, 3), 5);
        });

        testing.it("should handle negative numbers", () => {
            testing.toBe(add(-5, 3), -2);
        });
    });

    testing.describe("String Operations", () => {
        testing.it("should have correct length", () => {
            testing.assertEqual("Hello, World!".length(), 13);
        });
    });

    testing.printSummary();
}
```

---

## Module Usage Patterns

### Importing Multiple Modules

```stratos
use math;
use strings;
use log;

fn main() {
    log.info("Starting calculation");

    val result = math.sqrt(16.0);
    val formatted = strings.padLeft("" + result, 10, " ");

    log.info("Result: " + formatted);
}
```

### Aliases and Selective Imports

```stratos
use math as m;
use math.{sin, PI};
use strings.{trim, split};

fn main() {
    println(m.sqrt(16.0));    // 4
    println(sin(PI / 2.0));   // 1
    println(trim("  hi  "));  // hi
}
```

### The Standard Library Location

The interpreter finds these modules in its `std` directory. Set the `STRATOS_STD` environment variable to point it at a different copy:

```bash
STRATOS_STD=/path/to/stratos/std stratos run main.st
```

## See Also

- [Language Guide](/guide/basics) - Learn Stratos language features
- [Examples](https://github.com/Arthur-Kamau/stratos/tree/master/examples) - Practical code examples
- [API Reference](/stdlib/) - Complete API documentation
