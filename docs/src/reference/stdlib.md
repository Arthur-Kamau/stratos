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

```stratos
strings.toUpper(s: string) string
strings.toLower(s: string) string
strings.toTitle(s: string) string
```

### Trimming

```stratos
strings.trim(s: string) string
strings.trimLeft(s: string) string
strings.trimRight(s: string) string
strings.trimPrefix(s: string, prefix: string) string
strings.trimSuffix(s: string, suffix: string) string
```

### Splitting & Joining

```stratos
strings.split(s: string, separator: string) Array<string>
strings.join(parts: Array<string>, separator: string) string
```

### Searching

```stratos
strings.contains(s: string, substr: string) bool
strings.indexOf(s: string, substr: string) int
strings.lastIndexOf(s: string, substr: string) int
strings.startsWith(s: string, prefix: string) bool
strings.endsWith(s: string, suffix: string) bool
strings.count(s: string, substr: string) int
```

### Replacement

```stratos
strings.replace(s: string, old: string, new: string) string       // every occurrence
strings.replaceAll(s: string, old: string, new: string) string    // every occurrence
strings.replaceFirst(s: string, old: string, new: string) string  // the first occurrence only
strings.toBytes(s: string) Array<byte>
strings.fromBytes(bytes: Array<byte>) string
```

### Extraction

```stratos
strings.substring(s: string, start: int, end: int) string
strings.charAt(s: string, index: int) string
```

### Formatting

```stratos
strings.repeat(s: string, count: int) string
strings.padLeft(s: string, length: int, pad: string) string
strings.padRight(s: string, length: int, pad: string) string
```

### Utility

```stratos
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

```stratos
io.readFile(path: string) Result<string, Error>
io.writeFile(path: string, content: string) Result<bool, Error>
io.appendFile(path: string, content: string) Result<bool, Error>
io.readLines(path: string) Array<string>
io.exists(path: string) bool
io.remove(path: string) Result<bool, Error>
```

Functions that can fail return a `Result`. Handle it with `when`, test it with `isOk()` / `isErr()`, take a fallback with `unwrapOr(default)`, or call `unwrap()` when a failure should stop the program.

### File Handles, Temporary Files and File Information

```stratos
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

::: warning JSON limits
There is no `json.encode` / `json.decode`; a call to either is a compile error. `json.newEncoder` and `json.newDecoder` are declared but not implemented.
:::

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

`csv.parseFile(path)` and `csv.writeFile(path, rows)` do the same with files and return a `Result`. `csv.newReader` and `csv.newWriter` are declared but not implemented.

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

```stratos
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

```stratos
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

```stratos
crypto.sha256String(s: string) string
crypto.sha512String(s: string) string
crypto.sha1String(s: string) string
crypto.md5String(s: string) string
```

### Random

```stratos
crypto.randomBytes(length: int) Array<byte>
crypto.randomHex(length: int) string
crypto.randomBase64(length: int) string     // Base64 text encoding `length` random bytes
crypto.uuid() string                       // Generate UUID v4
```

### Incremental Hashing and HMAC

```stratos
crypto.newHash(algorithm: string) Hash                    // "md5", "sha1", "sha256", "sha512"
crypto.newHMAC(algorithm: string, key: Array<byte>) Hash
hash.update(bytes: Array<byte>) Hash
hash.updateString(s: string) Hash
hash.digest() Array<byte>
hash.digestHex() string
```

### Encryption (Symmetric) and Key Derivation

```stratos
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

```stratos
crypto.hashPassword(password: string) string
crypto.verifyPassword(password: string, hash: string) bool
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

::: warning Not available in every build
`crypto.hashPassword`, `crypto.verifyPassword` and `crypto.bcrypt` stop with `crypto.bcrypt is not implemented in this build (no bcrypt library linked)` unless the interpreter was built with a bcrypt library. `crypto.newCipher` and the RSA functions (`generateRSAKeyPair`, `rsaEncrypt`, `rsaDecrypt`, `rsaSign`, `rsaVerify`) are declared but not implemented; calling one is a compile error.
:::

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

```stratos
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

```stratos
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

```stratos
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

```stratos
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

```stratos
time.now() Time
time.date(year: int, month: int, day: int) Time
time.dateTime(year: int, month: int, day: int, hour: int, minute: int, second: int) Time
time.unix(seconds: int) Time
time.parse(value: string, layout: string) Result<Time, Error>
time.milliseconds(n), time.seconds(n), time.minutes(n), time.hours(n), time.days(n)   // Duration
time.sleep(ms or Duration) void
time.after(ms or Duration) Channel<Time>      // for select timeouts
time.newTimer(duration: Duration) Timer       // timer.channel receives once; stop(), reset()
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

::: warning Tickers
`time.newTicker` and `time.tick` return a `Ticker`, but its channel cannot be read from a program yet (the field is private and `select` does not accept a Ticker). Use a loop with `time.sleep` or a `Timer` for repeated work.
:::

---

## zip

Compression.

```stratos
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

::: warning Archives are not implemented yet
`zip.createArchive`, `zip.extractArchive`, `zip.listArchive`, `zip.addToArchive` and `zip.removeFromArchive` are declared but have no implementation. Calling one is a compile error (`'zip.createArchive' is not implemented`).
:::

---

## testing

Testing framework for unit tests and assertions.

### Import

```stratos
use testing;
```

### Test Functions

```stratos
testing.describe(suiteName: string, suiteBody: Function) void
testing.it(testName: string, testBody: Function) void
testing.skip(testName: string, testBody: Function) void
testing.beforeEach(action: Function) void
testing.afterEach(action: Function) void
testing.beforeAll(action: Function) void
testing.afterAll(action: Function) void
```

### Assertions

```stratos
testing.assertEqual(actual: any, expected: any) void
testing.assertNotEqual(actual: any, expected: any) void
testing.assertTrue(value: bool) void
testing.assertFalse(value: bool) void
testing.toBe(actual: any, expected: any) void
testing.toEqual(actual: any, expected: any) void
testing.toNotBe(actual: any, expected: any) void
```

### Results

```stratos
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
