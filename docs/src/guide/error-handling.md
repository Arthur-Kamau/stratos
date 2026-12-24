# Error Handling

Stratos provides multiple mechanisms for handling errors gracefully, from traditional try/catch blocks to Result types and optional values.

## Try/Catch Blocks

The most common way to handle errors:

```stratos
fn divide(a: int, b: int) int {
    if (b == 0) {
        throw Error("Division by zero");
    }
    return a / b;
}

fn main() {
    try {
        val result = divide(10, 0);
        println("Result: " + result);
    } catch (error) {
        println("Error: " + error.message);
    }
}
```

Output:
```
Error: Division by zero
```

## Error Types

### Built-in Error

```stratos
throw Error("Something went wrong");
```

### Custom Error Types

```stratos
use strings;

// Extend the built-in Error and pass the message to it with super(...)
class ValidationError : Error {
    pub var field: string;

    constructor(message: string, field: string) {
        super(message);
        this.field = field;
    }
}

fn validateEmail(email: string) {
    if (!strings.contains(email, "@")) {
        throw ValidationError("Invalid email format", "email");
    }
}

fn main() {
    try {
        validateEmail("invalid-email");
    } catch (error: ValidationError) {
        println("Validation failed for field: " + error.field);
        println("Message: " + error.message);
    } catch (error: Error) {
        println("General error: " + error.message);
    }
}
```

Output:
```
Validation failed for field: email
Message: Invalid email format
```

### Several Catch Clauses

A `try` can have several `catch` clauses. Each names the type it handles, and the first clause whose type matches the thrown value runs. A clause without a type (`catch (error)`) catches anything, so put it last. If no clause matches, the error keeps propagating to the caller.

Any value can be thrown: a class instance, an `Error`, or a plain string.

```stratos
class NotFound {
    pub var what: string;

    constructor(what: string) {
        this.what = what;
    }
}

fn risky(step: int) {
    if (step == 1) {
        throw NotFound("user 42");
    }
    if (step == 2) {
        throw "something odd";
    }
    val zero = 0;
    println(10 / zero);  // Division by zero is an error you can catch
}

fn attempt(step: int) {
    try {
        risky(step);
    } catch (e: NotFound) {
        println("Not found: " + e.what);
    } catch (e: string) {
        println("String thrown: " + e);
    } catch (e: Error) {
        println("Error: " + e.message);
    }
}

fn main() {
    attempt(1);  // Not found: user 42
    attempt(2);  // String thrown: something odd
    attempt(3);  // Error: Division by zero
}
```

A class that extends `Error` is caught both by a clause for its own type and by `catch (e: Error)`, so list the more specific clause first. A class that does not extend `Error` (like `NotFound` above) is only caught by its own type or by an untyped `catch (e)`.

### Uncaught Errors

An error that nothing catches stops the program and prints where it came from:

```
Runtime error: Uncaught Error: reached zero
  at boom (main.st:5)
  at boom (main.st:7)
  at main (main.st:11)
```

## Finally Block

Execute code regardless of whether an error occurred:

```stratos
use io;
use log;

fn processFile(filename: string) {
    val file = io.open(filename);

    try {
        val content = file.read();
        println(content);
    } catch (error) {
        log.error("Failed to read file: " + error.message);
    } finally {
        file.close();  // Always executed
        log.info("File closed");
    }
}
```

## Optional Values for Errors

Use Optional types instead of throwing errors:

```stratos
fn parseInt(str: string) int? {
    try {
        return Some(str as int);
    } catch (error) {
        return None;
    }
}

fn main() {
    val num1 = parseInt("42");
    val num2 = parseInt("not-a-number");

    when (num1) {
        Some(n) -> println("Parsed: " + n);
        None -> println("Failed to parse");
    }

    when (num2) {
        Some(n) -> println("Parsed: " + n);
        None -> println("Failed to parse");
    }
}
```

Output:
```
Parsed: 42
Failed to parse
```

## Result Type Pattern

A more explicit way to handle success/failure:

```stratos
// Result<T, E>, Ok and Err are built in

fn divide(a: double, b: double) Result<double, string> {
    if (b == 0.0) {
        return Err("Division by zero");
    }
    return Ok(a / b);
}

fn main() {
    val result = divide(10.0, 2.0);

    when (result) {
        Ok(value) -> println("Result: " + value);
        Err(error) -> println("Error: " + error);
    }

    val badResult = divide(10.0, 0.0);

    when (badResult) {
        Ok(value) -> println("Result: " + value);
        Err(error) -> println("Error: " + error);
    }
}
```

Output:
```
Result: 5
Error: Division by zero
```

A Result can also be tested and unwrapped without `when`:

```stratos
fn half(n: int) Result<int, string> {
    if (n % 2 != 0) {
        return Err("odd number");
    }
    return Ok(n / 2);
}

fn main() {
    println(half(10).isOk());        // true
    println(half(7).isErr());        // true
    println(half(10).unwrap());      // 5
    println(half(7).unwrapOr(0));    // 0 (the fallback, because the Result is an Err)
}
```

### Unwrapping with `expect`

`expect` takes the value out of a `Result` or an `Optional`, or runs its `else` block when there is none. The block must leave (with `return`, `break`, `continue` or `throw`); otherwise the compiler reports `The 'else' block of 'expect' must leave with return, break, continue or throw`. A name in parentheses after `else` receives the error of a `Result`:

```stratos
package main;

fn parsePort(text: string) Result<int, string> {
    val port = (text as? int) ?: return Err("not a number: " + text);
    if port < 1 || port > 65535 {
        return Err("out of range: " + text);
    }
    return Ok(port);
}

fn connect(text: string) {
    // The name in parentheses is bound to the error
    val port = expect parsePort(text) else (problem) {
        println("Cannot connect: " + problem);
        return;
    };
    println("Connecting to port " + port);
}

fn firstWord(words: Array<string>) string {
    // With an Optional there is no error value to bind
    val word = expect words.first() else {
        return "(none)";
    };
    return word;
}

fn main() {
    connect("8080");        // Connecting to port 8080
    connect("http");        // Cannot connect: not a number: http
    connect("70000");       // Cannot connect: out of range: 70000
    println(firstWord([])); // (none)
}
```

## Error Propagation

### Throwing Errors Up

```stratos
use io;

fn readConfig() string {
    val result = io.readFile("config.json");
    return when (result) {
        Ok(content) -> content;
        Err(error) -> throw Error("Cannot read config.json: " + error.message);
    };
}

fn initialize() {
    try {
        val config = readConfig();
        println("Config loaded");
    } catch (error) {
        println("Failed to initialize: " + error.message);
    }
}
```

### Using Result Type

```stratos
use io;

fn readConfig() Result<string, string> {
    val result = io.readFile("config.json");
    return when (result) {
        Ok(content) -> Ok(content);
        Err(error) -> Err(error.message);
    };
}

fn initialize() {
    val result = readConfig();

    when (result) {
        Ok(config) -> {
            println("Config loaded");
            // Use config
        }
        Err(message) -> {
            println("Failed to load config: " + message);
        }
    }
}
```

## Validation Pattern

```stratos
use strings;

class Validator {
    pub var errors: string;
    pub var count: int;

    constructor() {
        this.errors = "";
        this.count = 0;
    }

    pub fn validate(condition: bool, message: string) {
        if (!condition) {
            if (this.count > 0) {
                this.errors = this.errors + "\n";
            }
            this.errors = this.errors + message;
            this.count++;
        }
    }

    pub fn hasErrors() bool {
        return this.count > 0;
    }

    pub fn getErrors() string {
        return this.errors;
    }
}

class User {
    pub var name: string;
    pub var email: string;
    pub var age: int;

    pub fn validate() Result<bool, string> {
        val validator = Validator();

        validator.validate(
            this.name.length() > 0,
            "Name is required"
        );

        validator.validate(
            strings.contains(this.email, "@"),
            "Invalid email format"
        );

        validator.validate(
            this.age >= 18,
            "Must be at least 18 years old"
        );

        if (validator.hasErrors()) {
            return Err(validator.getErrors());
        }

        return Ok(true);
    }
}

fn main() {
    val user = User {
        name: "",
        email: "invalid",
        age: 15
    };

    val result = user.validate();

    when (result) {
        Ok(_) -> println("User is valid");
        Err(errors) -> {
            println("Validation errors:");
            println(errors);
        }
    }
}
```

## Async Error Handling

Handling errors in async functions:

```stratos
use async;
use log;

async fn fetchData(id: int) Result<string, string> {
    await async.delay(100);  // stands in for a slow operation

    if (id <= 0) {
        return Err("invalid id " + id);
    }
    return Ok("record " + id);
}

async fn main() {
    val result = await fetchData(7);

    when (result) {
        Ok(data) -> {
            log.info("Data fetched successfully");
            println(data);
        }
        Err(message) -> {
            log.error("Failed to fetch data: " + message);
        }
    }
}
```

An error thrown inside an async function surfaces where its Future is awaited, so `try { await task(); } catch (e) { ... }` works, and `future.catch((e) => fallback)` recovers without a `try`. See [Asynchronous Programming](/guide/async).

## Panic

For unrecoverable errors, `panic` stops the program. A panic cannot be caught with `try`/`catch`:

```stratos
fn criticalOperation(healthy: bool) {
    if (!healthy) {
        panic("Critical failure!");  // Prints "panic: Critical failure!" and exits with status 1
    }
}

fn main() {
    criticalOperation(true);
    println("still running");
    criticalOperation(false);
    println("never printed");
}
```

## Best Practices

::: tip Use appropriate error handling
- Use try/catch for exceptional situations
- Use Optional for expected failures (like parsing)
- Use Result type for operations that can fail in predictable ways
:::

::: tip Provide context
Always include helpful error messages that explain what went wrong and why:

```stratos
throw Error("Failed to connect to database at " + host + ":" + port);
```
:::

::: tip Don't swallow errors
Always handle errors appropriately. Don't catch and ignore:

```stratos
// Bad
try {
    riskyOperation();
} catch (error) {}  // Error ignored!

// Good
try {
    riskyOperation();
} catch (error) {
    log.error("Operation failed: " + error.message);
    // Handle or propagate
}
```
:::

::: warning Avoid panics
Use `panic()` only for truly unrecoverable errors. Prefer throwing recoverable errors.
:::

## Error Handling Quick Reference

| Mechanism | Use Case | Example |
|-----------|----------|---------|
| try/catch | Exceptional errors | `try { ... } catch (e) { ... }` |
| Optional | Expected failures | `fn parse(s: string) int?` |
| Result | Explicit success/fail | `fn divide(a, b) Result<double, string>` |
| throw | Raise error | `throw Error("message")` |
| panic | Unrecoverable error | `panic("critical failure")` |

## Next Steps

- [Async Programming](/guide/async) - Handle errors in async code
- [Null Safety](/guide/null-safety) - Using Optional types
- [Standard Library - log](/reference/stdlib#log) - Logging errors
