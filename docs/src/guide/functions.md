---
title: Functions
description: Function declarations, parameters, lambdas, and the pipe operator in Stratos
---

# Functions

Learn how to define and use functions in Stratos, including lambdas, higher-order functions, and the powerful pipe operator for function composition.

## Function Basics

### Simple Function Declaration

```stratos
package main;

fn greet() {
    println("Hello, Stratos!");
}

fn main() {
    greet();  // Call the function
}
// Output: Hello, Stratos!
```

### Functions with Parameters

```stratos
package main;

fn greet(name: string) {
    println("Hello, " + name + "!");
}

fn main() {
    greet("Alice");   // Hello, Alice!
    greet("Bob");     // Hello, Bob!
}
```

### Functions with Return Values

```stratos
package main;

fn add(a: int, b: int) int {
    return a + b;
}

fn multiply(x: double, y: double) double {
    return x * y;
}

fn main() {
    val sum = add(5, 3);               // 8
    val product = multiply(4.5, 2.0);  // 9

    println("Sum: " + sum);
    println("Product: " + product);
}
```

### Single-Expression Functions

For simple functions, you can omit the braces and `return`:

```stratos
package main;

fn square(x: int) int => x * x;

fn isEven(n: int) bool => n % 2 == 0;

fn max(a: int, b: int) int => if (a > b) a else b;

fn main() {
    println(square(5));      // 25
    println(isEven(4));      // true
    println(max(10, 20));    // 20
}
```

::: tip Single-Expression Syntax
Use `=` instead of braces for single-expression functions. This is more concise and common for simple utility functions.
:::

## Multiple Parameters

```stratos
package main;

fn calculateArea(width: double, height: double) double {
    return width * height;
}

fn formatName(first: string, last: string, middle: string) string {
    return first + " " + middle + " " + last;
}

fn main() {
    val area = calculateArea(5.0, 10.0);
    println("Area: " + area);  // Area: 50

    val fullName = formatName("John", "Doe", "Q");
    println(fullName);  // John Q Doe
}
```

## The Pipe Operator (|>)

The pipe operator allows you to chain function calls in a readable, left-to-right manner.

### Basic Pipe Usage

```stratos
package main;

fn twice(x: int) int {
    return x * 2;
}

fn square(x: int) int {
    return x * x;
}

fn main() {
    // Without pipe operator
    val result1 = square(twice(5));
    println(result1);  // 100

    // With pipe operator (more readable)
    val result2 = 5 |> twice() |> square();
    println(result2);  // 100

    // Equivalent to: square(twice(5))
}
```

### Pipe Operator Chains

```stratos
package main;

fn increment(x: int) int => x + 1;
fn twice(x: int) int => x * 2;
fn square(x: int) int => x * x;

fn main() {
    // Chain multiple operations
    val result = 3
        |> increment()  // 4
        |> twice()     // 8
        |> square();    // 64

    println(result);  // 64
}
```

### Pipe with String Operations

```stratos
package main;

use strings;

fn main() {
    val text = "  Hello, Stratos!  ";

    // Chain string transformations
    val result = text
        |> strings.trim()
        |> strings.toUpper()
        |> strings.replace("STRATOS", "WORLD");

    println(result);  // HELLO, WORLD!
}
```

::: tip Pipe Operator Benefits
The pipe operator makes data transformations more readable by showing the flow from left to right, avoiding deeply nested function calls.
:::

## Lambda Expressions (Arrow Functions)

Stratos supports concise anonymous functions using arrow syntax `=>`.

### Basic Syntax

```stratos
package main;

fn main() {
    // Single parameter
    val twice = (x) => x * 2;

    // Multiple parameters
    val add = (a, b) => a + b;

    // Block body lambda (explicit return)
    val multiply = (a, b) => {
        val result = a * b;
        return result;
    };

    println(twice(5));      // 10
    println(add(5, 3));      // 8
    println(multiply(4, 5)); // 20

    // Parameter types are optional; write them when you want them checked
    val half = (x: int) => x / 2;
    val area = (w: int, h: int) => w * h;

    // ...and the return type, written before the arrow
    val sum = (a: int, b: int) int => a + b;

    println(half(10));       // 5
    println(area(3, 4));     // 12
    println(sum(2, 3));      // 5
}
```

### Passing Lambdas as Arguments

Lambdas are commonly used as callbacks or with higher-order functions:

```stratos
package main;

fn process(value: int, callback: Function) int {
    return callback(value);
}

fn main() {
    // Pass lambda directly
    val result1 = process(10, (x) => x * 2);
    println(result1);  // 20

    val result2 = process(5, (x) => {
        val y = x + 1;
        return y * y;
    });
    println(result2);  // 36
}
```

### Capturing Variables (Closures)

Lambdas capture variables from their surrounding scope, creating closures:

```stratos
package main;

fn makeAdder(n: int) Function {
    return (x) => x + n;  // 'n' is captured from outer scope
}

fn makeMultiplier(factor: int) Function {
    return (x) => x * factor;
}

fn main() {
    val add10 = makeAdder(10);
    val add5 = makeAdder(5);

    println(add10(5));  // 15
    println(add5(5));   // 10

    val triple = makeMultiplier(3);
    println(triple(7)); // 21
}
```

::: info Closures
A closure is a function that captures variables from its surrounding scope. This allows you to create functions with "memory" of their environment.
:::

## Higher-Order Functions

Functions can accept other functions as parameters and return functions as results.

### Functions as Parameters

```stratos
package main;

// `fn(int) int` is the type of a function that takes an int and returns an int.
// `Function` also works when you do not want to spell the signature out.
fn apply(x: int, operation: fn(int) int) int {
    return operation(x);
}

fn twice(x: int) int => x * 2;
fn square(x: int) int => x * x;

fn main() {
    // Pass named functions directly
    val doubled = apply(5, twice);
    println(doubled);  // 10

    val squared = apply(5, square);
    println(squared);  // 25

    // A named function is a value: store it, or hand it to map
    val op = twice;
    println(op(8));                 // 16
    println([1, 2, 3].map(twice));  // [2, 4, 6]

    // Pass lambda expressions
    val tripled = apply(5, (x) => x * 3);
    println(tripled);  // 15
}
```

### Functions Returning Functions

```stratos
package main;

fn makeOperation(operation: string) fn(int) int {
    if (operation == "double") {
        return (x) => x * 2;
    } else if (operation == "square") {
        return (x) => x * x;
    } else {
        return (x) => x;  // identity
    }
}

fn main() {
    val doubler = makeOperation("double");
    val squarer = makeOperation("square");

    println(doubler(10));  // 20
    println(squarer(5));   // 25
}
```

### Practical Example: Array Operations

Arrays already have built-in `map`, `filter`, `forEach` and `reduce` methods. The versions below are written by hand to show how callbacks work.

```stratos
package main;

fn forEach(arr: Array<int>, action: Function) {
    for val item in arr {
        action(item);
    }
}

fn filter(arr: Array<int>, predicate: Function) Array<int> {
    var result: Array<int> = [];
    for val item in arr {
        if (predicate(item)) {
            result.push(item);
        }
    }
    return result;
}

fn map(arr: Array<int>, transform: Function) Array<int> {
    var result: Array<int> = [];
    for val item in arr {
        val transformed = transform(item);
        result.push(transformed);
    }
    return result;
}

fn main() {
    val numbers = [1, 2, 3, 4, 5, 6];

    // Print each number
    forEach(numbers, (n) => println(n));

    // Filter even numbers
    val evens = filter(numbers, (n) => n % 2 == 0);
    println(evens);  // [2, 4, 6]

    // Filter numbers > 3
    val large = filter(numbers, (n) => n > 3);
    println(large);  // [4, 5, 6]

    // Map: double each number
    val doubled = map(numbers, (n) => n * 2);
    println(doubled);  // [2, 4, 6, 8, 10, 12]
}
```

An empty array needs a type annotation (`var result: Array<int> = [];`) because there is no element to infer the type from. Arrays can also be joined with `+`: `[1, 2] + [3]` is `[1, 2, 3]`.

::: tip Higher-Order Functions
Higher-order functions that take functions as parameters (like `map`, `filter`, `forEach`) enable powerful functional programming patterns.
:::

## Function Composition

Combine functions to create more complex operations:

```stratos
package main;

fn add(a: int, b: int) int => a + b;
fn multiply(a: int, b: int) int => a * b;
fn subtract(a: int, b: int) int => a - b;

fn calculate(x: int, y: int) int {
    val sum = add(x, y);
    val product = multiply(x, y);
    return subtract(product, sum);
}

fn main() {
    val result = calculate(5, 3);
    // (5 * 3) - (5 + 3) = 15 - 8 = 7
    println(result);  // 7
}
```

## Recursive Functions

Functions can call themselves:

```stratos
package main;

fn factorial(n: int) int {
    if (n <= 1) {
        return 1;
    }
    return n * factorial(n - 1);
}

fn fibonacci(n: int) int {
    if (n <= 1) return n;
    return fibonacci(n - 1) + fibonacci(n - 2);
}

fn main() {
    println("Factorials:");
    for val i in 1..=5 {
        println("$i! = ${factorial(i)}");
    }

    println("\nFibonacci:");
    for val i in 0..=10 {
        println("fib($i) = ${fibonacci(i)}");
    }
}
```

**Output:**
```
Factorials:
1! = 1
2! = 2
3! = 6
4! = 24
5! = 120

Fibonacci:
fib(0) = 0
fib(1) = 1
fib(2) = 1
fib(3) = 2
fib(4) = 3
fib(5) = 5
fib(6) = 8
fib(7) = 13
fib(8) = 21
fib(9) = 34
fib(10) = 55
```

::: warning Deep Recursion
Recursive functions without tail-call optimization can cause stack overflow for large inputs. Consider iterative solutions for deep recursion.
:::

## Default Parameters

Functions can have default parameter values:

```stratos
package main;

fn greet(name: string, greeting: string = "Hello") {
    println(greeting + ", " + name + "!");
}

fn main() {
    greet("Alice");              // Hello, Alice!
    greet("Bob", "Hi");          // Hi, Bob!
    greet("Charlie", "Welcome"); // Welcome, Charlie!
}
```

### Named Arguments

Arguments can be passed by name, in any order. This reads well when a function has several parameters of the same type:

```stratos
package main;

fn connect(host: string, port: int = 8080, secure: bool = false) string {
    val scheme = if (secure) "https" else "http";
    return "${scheme}://${host}:${port}";
}

fn main() {
    println(connect("localhost"));                           // http://localhost:8080
    println(connect(host: "example.com", secure: true));     // https://example.com:8080
    println(connect(port: 443, secure: true, host: "a.io")); // https://a.io:443
}
```

## Variadic Functions

Variadic functions accept a variable number of arguments of the same type, similar to Go's variadic parameters. The variadic parameter is declared with `...` before the parameter name and must be the last parameter.

### Basic Variadic Functions

```stratos
package main;

fn sum(...numbers: int) int {
    var total = 0;
    for val num in numbers {
        total += num;
    }
    return total;
}

fn main() {
    println(sum(1, 2, 3));           // 6
    println(sum(10, 20, 30, 40));    // 100
    println(sum(5));                 // 5
    println(sum());                  // 0 (empty)

    // Spread an array into the variadic parameter
    val values = [4, 5, 6];
    println(sum(...values));         // 15
}
```

### Variadic Functions with Other Parameters

You can mix regular parameters with variadic parameters:

```stratos
package main;

fn printWithPrefix(prefix: string, ...messages: string) {
    for val msg in messages {
        println("$prefix: $msg");
    }
}

fn average(label: string, ...values: double) double {
    var sum = 0.0;
    var count = 0;
    for val v in values {
        sum += v;
        count++;
    }
    if (count == 0) {
        return 0.0;
    }
    return sum / count;
}

fn main() {
    printWithPrefix("INFO", "Starting application", "Loading config", "Ready");
    // Output:
    // INFO: Starting application
    // INFO: Loading config
    // INFO: Ready

    val avg = average("Scores", 85.5, 92.0, 78.5, 90.0);
    println("Average: " + avg);  // Average: 86.5
}
```

### Practical Example: String Joining

```stratos
package main;

fn join(separator: string, ...parts: string) string {
    var result = "";
    var first = true;
    for val part in parts {
        if (first) {
            result = part;
            first = false;
        } else {
            result = result + separator + part;
        }
    }
    return result;
}

fn main() {
    val path = join("/", "home", "user", "documents", "file.txt");
    println(path);  // home/user/documents/file.txt

    val csv = join(", ", "Alice", "Bob", "Charlie", "David");
    println(csv);  // Alice, Bob, Charlie, David
}
```

### Variadic with Type Constraints

```stratos
package main;

fn max(first: int, ...numbers: int) int {
    var maximum = first;
    for val num in numbers {
        if (num > maximum) {
            maximum = num;
        }
    }
    return maximum;
}

fn min(first: int, ...numbers: int) int {
    var minimum = first;
    for val num in numbers {
        if (num < minimum) {
            minimum = num;
        }
    }
    return minimum;
}

fn main() {
    println("Max: " + max(5, 2, 9, 1, 7));    // Max: 9
    println("Min: " + min(5, 2, 9, 1, 7));    // Min: 1
}
```

::: info Variadic Parameters
- Variadic parameters are declared with `...` before the parameter name
- Must be the last parameter in the function signature
- Inside the function it is an array: iterate over it with `for`, index it (`numbers[0]`), or call array methods such as `numbers.length()`
- Pass an existing array with the spread operator: `sum(...values)`
- Similar to Go's variadic parameters and Java's varargs
:::

::: tip When to Use Variadic Functions
Use variadic functions when:
- The number of arguments varies naturally (like `sum`, `max`, `join`)
- You want a cleaner API than passing an array
- The function conceptually operates on a group of similar items
:::

## Complete Example: Math Utilities

```stratos
package main;

use math;

// Basic arithmetic functions
fn add(a: int, b: int) int => a + b;
fn subtract(a: int, b: int) int => a - b;
fn multiply(a: int, b: int) int => a * b;
fn divide(a: int, b: int) int => a / b;

// Utility functions
fn square(x: int) int => x * x;
fn cube(x: int) int => x * x * x;
fn twice(x: int) int => x * 2;
fn increment(x: int) int => x + 1;

// Higher-level functions
fn isEven(n: int) bool => n % 2 == 0;
fn isOdd(n: int) bool => !isEven(n);

fn isPrime(n: int) bool {
    if (n <= 1) return false;
    if (n <= 3) return true;

    if (n % 2 == 0 || n % 3 == 0) {
        return false;
    }

    var i = 5;
    while (i * i <= n) {
        if (n % i == 0 || n % (i + 2) == 0) {
            return false;
        }
        i += 6;
    }

    return true;
}

// Pipe operator examples
fn processNumber(x: int) int {
    return x
        |> increment()   // x + 1
        |> twice()      // (x + 1) * 2
        |> square();     // ((x + 1) * 2)^2
}

fn main() {
    // Test basic functions
    println("5 + 3 = ${add(5, 3)}");
    println("10 - 4 = ${subtract(10, 4)}");
    println("6 * 7 = ${multiply(6, 7)}");
    println("20 / 4 = ${divide(20, 4)}");

    // Test utility functions
    println("\nSquares:");
    for val i in 1..=5 {
        println("$i^2 = ${square(i)}");
    }

    // Test pipe operator
    println("\nPipe operator:");
    val result = processNumber(3);
    // 3 -> 4 -> 8 -> 64
    println("processNumber(3) = $result");

    // Test prime checking
    println("\nPrime numbers from 1 to 20:");
    for val i in 1..=20 {
        if (isPrime(i)) {
            println(i);
        }
    }

    // Even/Odd classification
    println("\nEven/Odd:");
    for val i in 1..=10 {
        val type = if (isEven(i)) "even" else "odd";
        println("$i is $type");
    }
}
```

## Complete Callback Example

```stratos
package main;

fn main() {
    println("--- Callback Showcase ---");

    // 1. Simple callback
    fn apply(value: int, op: Function) int {
        return op(value);
    }

    val res1 = apply(10, (x) => x * 2);
    println("10 * 2 = " + res1);

    // 2. Closure capturing environment
    val factor = 5;
    val res2 = apply(3, (x) => x * factor);
    println("3 * 5 = " + res2);

    // 3. Returning a function (Higher-Order Function)
    fn makeAdder(n: int) Function {
        return (x) => x + n;
    }

    val add10 = makeAdder(10);
    println("5 + 10 = " + add10(5));

    // 4. Map implementation using callbacks
    fn map(arr: Array<int>, transform: Function) Array<int> {
        var result: Array<int> = [];

        for val i in 0..arr.length() {
            val item = arr[i];
            val transformed = transform(item);
            result.push(transformed);
        }
        return result;
    }

    val numbers = [1, 2, 3, 4, 5];
    val doubled = map(numbers, (x) => x * 2);
    println("Doubled: ${doubled}");  // Doubled: [2, 4, 6, 8, 10]

    println("--- Done ---");
}
```

## Best Practices

::: tip Use the Pipe Operator
For function chains, the pipe operator improves readability by showing the data flow from left to right.
:::

::: tip Single Responsibility
Each function should do one thing well. Break complex operations into smaller, composable functions.
:::

::: tip Meaningful Names
Function names should clearly describe what they do. Use verbs for actions (`calculate`, `process`, `validate`).
:::

::: tip Lambda Syntax
Use `=>` (fat arrow) for lambda expressions. This is the modern, concise syntax for anonymous functions.
:::

::: info Type Annotations
Always specify parameter and return types for clarity and type safety. This helps catch errors at compile time.
:::

::: warning Keyword Conflicts
Avoid using keywords like `val`, `var`, `fn`, `if`, etc. as parameter names. Use descriptive names like `value`, `item`, `element` instead.
:::

::: warning Avoid Deep Recursion
Recursive functions without tail-call optimization can cause stack overflow for large inputs. Consider iterative solutions when recursion depth is significant.
:::

## Function Quick Reference

| Feature | Syntax | Example |
|---------|--------|---------|
| Basic function | `fn name() { ... }` | `fn greet() { print("Hi"); }` |
| With parameters | `fn name(param: Type)` | `fn add(a: int, b: int)` |
| With return type | `fn name() Type` | `fn twice(x: int) int` |
| Single expression | `fn name() Type = expr` | `fn square(x: int) int = x * x` |
| Pipe operator | `value \|> func()` | `5 \|> twice() \|> square()` |
| Lambda (single expr) | `(params) => expr` | `(x) => x * 2` |
| Lambda (block) | `(params) => { ... }` | `(x) => { return x * 2; }` |
| Lambda (typed) | `(params) Type => expr` | `(a: int, b: int) int => a + b` |
| Higher-order function | `fn name(f: Function) Type` | `fn apply(x: int, f: Function) int` |
| Closure | `return (params) => expr` | `return (x) => x + n` |
| Function type | `fn(ParamTypes) ReturnType` | `fn apply(x: int, f: fn(int) int) int` |
| Default parameter | `fn name(p: Type = val)` | `fn greet(name: string = "User")` |
| Named argument | `name(param: value)` | `greet(greeting: "Hi", name: "Bo")` |
| Spread | `name(...array)` | `sum(...values)` |
| Variadic | `fn name(...args: Type)` | `fn sum(...nums: int) int` |

## Next Steps

- [Control Flow](/guide/control-flow) - Learn about conditionals and loops
- [Object-Oriented Programming](/guide/oop) - Work with classes and methods
- [Asynchronous Programming](/guide/async) - Async functions and Futures
- [Error Handling](/guide/error-handling) - Handle errors with Result types