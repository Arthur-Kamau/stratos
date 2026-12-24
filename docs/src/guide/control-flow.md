---
title: Control Flow
description: If statements, loops, and pattern matching in Stratos
---

# Control Flow

Learn how to control program flow in Stratos using conditionals, loops, and pattern matching.

## If Statements

### Basic If-Else

```stratos
package main;

fn main() {
    val age = 20;

    if (age >= 18) {
        println("Adult");
    } else {
        println("Minor");
    }
}
```

### If-Else-If Chains

```stratos
package main;

fn main() {
    val age = 20;

    if (age > 60) {
        println("Senior");
    } else if (age > 18) {
        println("Adult");
    } else {
        println("Child");
    }
}
```

### If as Expression (Ternary)

In Stratos, `if` is an expression that returns a value:

```stratos
package main;

fn main() {
    val age = 20;
    val status = if (age >= 18) "Adult" else "Minor";
    println(status);  // "Adult"

    // More complex example
    val grade = 85;
    val result = if (grade >= 90) "Excellent"
        else if (grade >= 75) "Good"
        else if (grade >= 60) "Pass"
        else "Fail";
    println(result);  // "Good"
}
```

::: tip If as Expression
In Stratos, `if` is an expression that returns a value. This allows you to assign the result directly to a variable, reducing the need for mutable state. The condition of an `if` expression must be written in parentheses (`if (age >= 18) ...`), and each branch is a single expression, not a `{ ... }` block. Use `when` if a branch needs several statements.
:::

## While Loops

### Basic While Loop

```stratos
package main;

fn main() {
    var i = 0;
    while (i < 10) {
        println(i);
        i++;
    }
}
// Prints: 0, 1, 2, 3, 4, 5, 6, 7, 8, 9
```

### While with Break

```stratos
package main;

fn main() {
    var count = 0;
    while (true) {
        println(count);
        count++;

        if (count >= 5) {
            break;  // Exit the loop
        }
    }
}
// Prints: 0, 1, 2, 3, 4
```

### While with Continue

```stratos
package main;

fn main() {
    var i = 0;
    while (i < 10) {
        i++;

        if (i % 2 == 0) {
            continue;  // Skip even numbers
        }

        println(i);
    }
}
// Prints: 1, 3, 5, 7, 9
```

::: tip Loop Control
Use `break` to exit a loop early and `continue` to skip to the next iteration. These are especially useful with infinite loops or when processing collections.
:::

## For Loops

### Iterating Over Arrays

```stratos
package main;

fn main() {
    val fruits = ["apple", "banana", "orange"];

    for val fruit in fruits {
        println(fruit);
    }
}
// Output:
// apple
// banana
// orange
```

### Iterating with Index

```stratos
package main;

fn main() {
    val numbers = [10, 20, 30, 40, 50];

    for val i in 0..numbers.length() {
        println("Index $i: ${numbers[i]}");
    }
}
// Output:
// Index 0: 10
// Index 1: 20
// Index 2: 30
// Index 3: 40
// Index 4: 50
```

### Range-Based Loops

```stratos
package main;

fn main() {
    // Loop from 0 to 4 (the end of `..` is exclusive)
    for val i in 0..5 {
        println(i);
    }
    // Prints: 0, 1, 2, 3, 4

    // Use with array length
    val items = ["a", "b", "c"];
    for val i in 0..items.length() {
        println("Item $i: ${items[i]}");
    }
}
```

::: info Range Syntax
- `a..b` creates a range from `a` to `b-1` (exclusive end)
- `a..=b` creates a range from `a` to `b` (inclusive end)
- `a..b step n` and `a..=b step n` count up in steps of `n`
- `a downTo b` counts down from `a` to `b` (inclusive); `a downTo b step n` counts down in steps of `n`
:::

```stratos
package main;

fn main() {
    for val i in 0..10 step 3 {
        print(i + " ");      // 0 3 6 9
    }
    println("");

    for val i in 0..=10 step 5 {
        print(i + " ");      // 0 5 10
    }
    println("");

    for val i in 5 downTo 1 {
        print(i + " ");      // 5 4 3 2 1
    }
    println("");

    for val i in 10 downTo 0 step 5 {
        print(i + " ");      // 10 5 0
    }
    println("");
}
```

The step must be greater than zero. A step of zero or less stops the program with `The step of a range must be greater than 0, got 0`.

### Iterating Over Strings

Strings are iterable in Stratos, allowing you to loop over each character:

```stratos
package main;

use strings;

fn main() {
    val text = "Hello";

    // Iterate over each character
    for val char in text {
        println(char);
    }
    // Output: H, e, l, l, o (each on a new line)

    // You can also use index-based iteration
    for val i in 0..strings.length(text) {
        val char = strings.charAt(text, i);
        println("Character at " + i + ": " + char);
    }
}
```

::: tip String Iteration
Both approaches work for string iteration:
- `for val char in text` - Direct character iteration
- `for val i in 0..length(text)` with `charAt(text, i)` - Index-based access

Choose the approach that best fits your use case.
:::

## Pattern Matching (When)

Stratos provides powerful pattern matching with the `when` expression.

### Basic When Expression

```stratos
package main;

fn main() {
    val userType = "admin";

    when (userType) {
        "admin" -> {
            println("Full Access");
        }
        "editor" -> {
            println("Edit Access");
        }
        "viewer" -> {
            println("Read Only");
        }
        else -> {
            println("No Access");
        }
    }
}
// Output: Full Access
```

### When as Expression

```stratos
package main;

fn main() {
    val userType = "editor";

    val accessLevel = when (userType) {
        "admin" -> "Full Access";
        "editor" -> "Edit Access";
        "viewer" -> "Read Only";
        else -> "No Access";
    };

    println(accessLevel);  // "Edit Access"
}
```

### Arm Separators and Exhaustiveness

An arm may end with `;`, with `,` or simply at the end of its line:

```stratos
package main;

enum Light {
    Red,
    Amber,
    Green
}

fn action(light: Light) string {
    // Arms may end with `;`, with `,` or at the end of the line
    return when (light) {
        Light.Red -> "stop",
        Light.Amber -> "wait"
        Light.Green -> "go"
    };
}

fn main() {
    println(action(Light.Amber));   // wait
    println(Light.Green);           // Light.Green
}
```

A `when` that is used as a value must cover every case. For an enum that means every variant, for an Optional both `Some` and `None`, for a Result both `Ok` and `Err`, or else an `else` arm:

```
[Error] main.st:12:12: This 'when' is used as a value but does not cover every case: Light.Green is missing. Add the missing case or an 'else'.
```

Types with an open set of values (`int`, `string` and so on) can never be covered by listing cases, so a `when` over one of them that is used as a value needs an `else`:

```
[Error] main.st:4:13: This 'when' is used as a value but has no 'else': its cases cannot cover every value of the subject. Add an 'else' case.
```

When one arm lists several alternatives, they must bind the same names (`Some(a), None -> ...` is rejected), because the body runs for any of them.

### Pattern Matching with Numbers

```stratos
package main;

fn main() {
    val score = 85;

    val grade = when (score) {
        in 90..=100 -> "A";
        in 80..=89 -> "B";
        in 70..=79 -> "C";
        in 60..=69 -> "D";
        else -> "F";
    };

    println("Grade: " + grade);  // "Grade: B"
}
```

### Multiple Conditions

```stratos
package main;

fn main() {
    val day = "Monday";

    when (day) {
        "Monday", "Tuesday", "Wednesday", "Thursday", "Friday" -> {
            println("Weekday");
        }
        "Saturday", "Sunday" -> {
            println("Weekend");
        }
        else -> {
            println("Invalid day");
        }
    }
}
// Output: Weekday
```

### Pattern Matching with Guards

Guards allow you to add conditions to patterns:

```stratos
package main;

fn main() {
    val age = 25;
    val hasLicense = true;

    when (age) {
        _ if age >= 18 and hasLicense -> {
            println("Can drive");
        }
        _ if age >= 18 -> {
            println("Can vote but not drive");
        }
        else -> {
            println("Minor");
        }
    }
}
// Output: Can drive
```

::: info Logical Operators
Use `and`, `or`, and `not` keywords for better readability. The `&&`, `||`, and `!` symbols are also supported for compatibility.
:::

## Complete Example: Number Classifier

Here's a complete program demonstrating various control flow constructs:

```stratos
package main;

fn classifyNumber(num: int) string {
    return when {
        num < 0 -> "Negative";
        num == 0 -> "Zero";
        num > 0 and num <= 10 -> "Small Positive";
        num > 10 and num <= 100 -> "Medium Positive";
        else -> "Large Positive";
    };
}

fn isPrime(n: int) bool {
    if (n <= 1) return false;
    if (n <= 3) return true;

    var i = 2;
    while (i * i <= n) {
        if (n % i == 0) {
            return false;
        }
        i++;
    }

    return true;
}

fn main() {
    // Test classification
    val numbers = [-5, 0, 7, 42, 150];

    for val num in numbers {
        val classification = classifyNumber(num);
        println("$num is $classification");
    }

    // Check for primes
    println("\nPrime numbers from 1 to 20:");
    for val i in 1..=20 {
        if (isPrime(i)) {
            println(i);
        }
    }

    // User type access control
    val users = ["admin", "editor", "viewer", "guest"];

    for val user in users {
        val access = when (user) {
            "admin" -> "full";
            "editor" -> "write";
            "viewer" -> "read";
            else -> "none";
        };

        println("$user has $access access");
    }
}
```

**Output:**
```
-5 is Negative
0 is Zero
7 is Small Positive
42 is Medium Positive
150 is Large Positive

Prime numbers from 1 to 20:
2
3
5
7
11
13
17
19

admin has full access
editor has write access
viewer has read access
guest has none access
```

## FizzBuzz Example

A classic programming exercise demonstrating control flow:

```stratos
package main;

fn main() {
    for val i in 1..=100 {
        val output = when {
            i % 15 == 0 -> "FizzBuzz";
            i % 3 == 0 -> "Fizz";
            i % 5 == 0 -> "Buzz";
            else -> "$i";
        };

        println(output);
    }
}
```

## Pattern Matching with Option Types

When expressions work seamlessly with Option types:

```stratos
package main;

fn divide(a: int, b: int) Option<int> {
    if (b == 0) {
        return None;
    }
    return Some(a / b);
}

fn main() {
    val result = divide(10, 2);

    when (result) {
        Some(value) -> println("Result: " + value);
        None -> println("Cannot divide by zero");
    }
}
```

## Pattern Matching with Result Types

Handle errors elegantly with Result pattern matching:

```stratos
package main;

fn parseAge(input: string) Result<int, Error> {
    // `as?` gives Some(value) or None; `?:` leaves the function when it is None
    val age = (input as? int) ?: return Err(Error("Not a number"));

    if (age < 0) {
        return Err(Error("Age cannot be negative"));
    }
    if (age > 150) {
        return Err(Error("Age seems unrealistic"));
    }
    
    return Ok(age);
}

fn main() {
    val inputs = ["25", "-5", "200", "abc"];

    for val input in inputs {
        val result = parseAge(input);

        when (result) {
            Ok(age) -> println("$input is valid: $age years");
            Err(error) -> println("$input is invalid: ${error.message}");
        }
    }
}
```

::: tip Match vs When
`when` is the only pattern matching construct. It handles plain values, ranges, guards, and `Result` and `Optional` values. There is no `match` keyword.
:::

## Best Practices

::: tip Use When for Multiple Conditions
Pattern matching with `when` is more readable than long if-else-if chains, especially when dealing with multiple cases.
:::

::: tip Prefer Expressions Over Statements
Use `if` and `when` as expressions to reduce mutable variables and make code more functional. This leads to fewer bugs and more predictable code.
:::

::: tip Exhaustive Pattern Matching
Always handle all cases in pattern matching. Use the `else` branch when you can't enumerate all possibilities.
:::

::: warning Avoid Infinite Loops
Always ensure your `while` loops have a proper exit condition or use `break` to exit. Infinite loops can hang your program.
:::

::: info Exhaustive Matching
The `else` branch in `when` expressions is required unless all possible cases are covered. This prevents runtime errors from unhandled cases.
:::

::: tip Use Guards for Complex Conditions
When patterns need additional conditions, use guards (`_ if condition`) to keep your pattern matching clean and readable.
:::

## Control Flow Quick Reference

| Construct | Purpose | Example |
|-----------|---------|---------|
| `if-else` | Conditional execution | `if (x > 0) { ... } else { ... }` |
| `if` expression | Conditional value | `val result = if (x > 0) "pos" else "neg"` |
| `while` | Loop while condition is true | `while (i < 10) { i++; }` |
| `for-in` | Iterate over collection | `for val x in array { ... }` |
| `range` | Numeric range (`..` excludes the end, `..=` includes it) | `for val i in 0..5 { ... }` |
| `step`, `downTo` | Stepped and descending ranges | `for val i in 10 downTo 0 step 2 { ... }` |
| `when` | Pattern matching | `when (x) { 1 -> ...; else -> ...; }` |
| `when` expression | Pattern matching value | `val result = when (x) { ... }` |
| `when` with guards | Conditional patterns | `_ if condition -> ...` |
| `when` on `Result`/`Optional` | Pattern matching on wrapped values | `when (result) { Ok(v) -> ...; Err(e) -> ...; }` |
| `break` | Exit loop early | `break;` |
| `continue` | Skip to next iteration | `continue;` |
| `return` | Exit function | `return value;` |
| `defer` | Execute on function exit | `defer cleanup();` |

## Advanced Pattern Matching

### Destructuring in Patterns

```stratos
package main;

class Point {
    pub var x: int;
    pub var y: int;

    constructor(x: int, y: int) {
        this.x = x;
        this.y = y;
    }
}

fn classifyPoint(point: Point) string {
    return when {
        point.x == 0 and point.y == 0 -> "Origin";
        point.x == 0 -> "On Y-axis";
        point.y == 0 -> "On X-axis";
        point.x > 0 and point.y > 0 -> "Quadrant I";
        point.x < 0 and point.y > 0 -> "Quadrant II";
        point.x < 0 and point.y < 0 -> "Quadrant III";
        else -> "Quadrant IV";
    };
}

fn main() {
    val points = [
        Point(0, 0),
        Point(3, 4),
        Point(-2, 5),
        Point(-1, -3)
    ];

    for val point in points {
        val location = classifyPoint(point);
        println("(${point.x}, ${point.y}) is at: $location");
    }
}
```

## Next Steps

- [Functions](/guide/functions) - Learn about function definitions and lambdas
- [Error Handling](/guide/error-handling) - Work with Result and Option types
- [Collections](/stdlib/collections) - Working with arrays, maps, and sets