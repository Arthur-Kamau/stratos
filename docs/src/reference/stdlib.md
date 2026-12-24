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
strings.replace(s: string, old: string, new: string) string
strings.replaceAll(s: string, old: string, new: string) string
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

Functions that can fail return a `Result`. Handle it with `when`, or call `unwrap()` when a failure should stop the program.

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

    // Decode from JSON into an object of the same class as the prototype
    val parsed = json.jsonUnmarshal("{\"name\": \"Zed\", \"age\": 4}", User("", 0));
    println(parsed.name);  // Zed
}
```

::: warning JSON limits
There is no `json.encode` / `json.decode`. `json.jsonStringify` works for class instances, arrays, strings and numbers, but returns `null` for a map literal. `json.jsonParse` returns a `JsonValue` that cannot be printed or unwrapped yet; use `json.jsonUnmarshal` with a prototype object to read JSON.
:::

### encoding/base64

Base64 encoding and decoding.

```stratos
use base64;

fn main() {
    val original = "Hello, Stratos!";

    // Encode
    val encoded = base64.encodeString(original);
    println(encoded);  // SGVsbG8sIFN0cmF0b3Mh

    // Decode (returns a Result)
    val decoded = base64.decodeString(encoded);
    println(decoded.unwrap());  // Hello, Stratos!
}
```

### encoding/csv

CSV parsing and generation.

::: warning Not working yet
`csv.parse` runs, but the value it returns cannot be used: it is neither an array you can loop over nor a `Result` you can match or unwrap (`For loop requires an iterable ..., got: Result<Array<Array<string>>,Error>`). To read simple CSV today, split the text yourself with `strings.split`.
:::

```stratos
use strings;

fn main() {
    val csvData = "name,age,city\nAlice,30,NYC\nBob,25,LA";

    for line in strings.split(csvData, "\n") {
        val fields = strings.split(line, ",");
        println(fields[0]);  // name, Alice, Bob (one per line)
    }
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

::: warning Not yet implemented
`async.all`, `async.race`, `async.timeout` and the `.then()` / `.catch()` / `.finally()` methods do not exist. Async calls run one after another, not concurrently. See the [async guide](/guide/async).
:::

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
crypto.randomBase64(length: int) string     // declared, not implemented yet
crypto.uuid() string                       // Generate UUID v4
```

### Encryption (Symmetric)

```stratos
crypto.aesEncrypt(plaintext: Array<byte>, key: Array<byte>, iv: Array<byte>) Array<byte>
crypto.aesDecrypt(ciphertext: Array<byte>, key: Array<byte>, iv: Array<byte>) Array<byte>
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
`crypto.hashPassword`, `crypto.verifyPassword` and `crypto.bcrypt` stop with `crypto.bcrypt is not implemented in this build (no bcrypt library linked)` unless the interpreter was built with a bcrypt library. `crypto.randomBase64` and the AES functions are declared but have no implementation yet. The hashing functions (`md5String`, `sha1String`, `sha256String`, `sha512String`), `uuid` and `randomHex` work.
:::

---
---

## os

Operating system interface for file system, processes, and environment.

::: warning Not working in the current build
Every `os` function tried against the current interpreter (`getenv`, `getpid`, `getcwd`, `homedir`, `hostname`, `platform`, `arch`, `exec`, `system`) stops with `Function 'os::<name>' is declared but not implemented`. The signatures below are the module's declared API; the example at the end of this section does not run yet. File operations are in the `io` module, which works.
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
os.exit(code: int) void
os.getpid() int
```

### Environment

```stratos
os.getenv(name: string) string
os.setenv(name: string, value: string) void
os.environ() Map<string, string>
os.getcwd() string                          // Current working directory
os.chdir(path: string) Result<void, Error>  // Change directory
os.homedir() string
os.tmpdir() string
```

### Platform Info

```stratos
os.platform() Platform
os.arch() Arch
os.hostname() string
```

### Example

```stratos
use os;
use io;
use log;

fn main() {
    // File operations
    val filename = "data.txt";
    io.writeFile(filename, "Hello, Stratos!");

    if (io.exists(filename)) {
        val content = io.readFile(filename).unwrap();
        log.info("Content: " + content);
    }

    // Environment variables
    val home = os.getenv("HOME");
    log.info("Home directory: " + home);

    // Process execution
    val result = os.execWithOutput("ls", ["-la"]);
    when (result) {
        Ok(output) -> log.info("Output: " + output);
        Err(error) -> log.error("ls failed: " + error.message);
    }

    // Platform info
    log.info("Platform: " + os.platform());
    log.info("Architecture: " + os.arch());
    log.info("Hostname: " + os.hostname());
}
```

---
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

### Selective Imports (Future Feature)

```stratos
// Planned syntax - does not parse yet
use math.{sin, cos, PI};
use strings.{trim, split};
```

## See Also

- [Language Guide](/guide/basics) - Learn Stratos language features
- [Examples](https://github.com/Arthur-Kamau/stratos/tree/master/examples) - Practical code examples
- [API Reference](/stdlib/) - Complete API documentation
