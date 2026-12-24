---
title: Basics
description: Variables, types, and basic operations in Stratos
---

# Basic Syntax and Operations

Learn the fundamentals of Stratos programming including variables, types, and basic operations.

## Variable Declarations

Stratos supports both mutable and immutable variables with type inference.

### Immutable Variables (val)

```stratos
package main;

fn main() {
    // Type inference
    val name = "Stratos";
    val age = 25;
    val pi = 3.14159;

    // Explicit types
    val country: string = "Kenya";
    val year: int = 2024;
    val temperature: double = 36.5;
}
```

### Mutable Variables (var)

```stratos
package main;

fn main() {
    // Can be reassigned
    var counter = 0;
    counter = counter + 1;
    counter++;  // Increment operator

    var status = "pending";
    status = "completed";
}
```

## Type Checking

Stratos checks types before a program runs. `stratos check` and `stratos run` both reject a program with any of these mistakes, and nothing is executed:

| Mistake | Example | Error |
|---------|---------|-------|
| Assigning to a `val` | `val x = 1; x = 2;` | `Cannot assign to 'x': it is declared with 'val'.` |
| Initialiser of the wrong type | `val n: int = "five";` | `Type mismatch: 'n' is declared as 'int' but its initialiser is of type 'string'.` |
| Argument of the wrong type | `square("3")` | `Argument 1 of 'square' must be of type 'int', found 'string'.` |
| Returning the wrong type | `fn f() int { return "x"; }` | `Return type mismatch: function is declared to return 'int' but returns 'string'.` |
| Function that can end without returning | `fn f(n: int) int { if n > 0 { return 1; } }` | `Missing return: 'f' is declared to return 'int' ...` |
| Unknown type name | `val u: Usr = ...` | `Unknown type 'Usr': no class, struct, enum, interface or type alias with that name is declared.` |
| Two functions with the same name | `fn f() {}` twice | `Function 'f' is already defined in this file.` |
| Call to a function a module does not have | `math.cube(2.0)` | `Module 'math' has no function 'cube'.` |
| Wrong number of arguments, or an unknown argument name (functions, constructors, methods) | `f(1, 2)`, `f(b: 1)`, `a.m(1, 2)` | `'f' takes 1 argument, found 2.` / `'f' has no parameter named 'b'.` / `'A.m' takes 1 argument, found 2.` |
| Wrong payload in `Some`, `Ok` or `Err` | `fn f() int? { return Some("x"); }` | `Some(...) holds a value of type 'string', but the function is declared to return 'int?': Some must hold a value of type 'int'.` |
| Wrong element type in a typed array or map literal | `val xs: Array<string> = ["a", 1];` | `Type mismatch: element 2 of 'xs' is of type 'int', but 'xs' is declared as 'Array<string>'.` |
| `None` where the type is not optional | `val s: string = None;` | `None cannot be assigned to 's': its type is 'string'. Declare it as 'string?' to allow None.` |
| Member access on an Optional that was not checked | `user.name` where `user: User?` | `'user' may be None (its type is 'User?'): use 'user?.name', or check it first (if user != None { ... }).` |
| A `when` used as a value that misses a case, or has no `else` over an `int` or `string` | `val s = when (c) { C.A -> 1; };` | `This 'when' is used as a value but does not cover every case: C.B is missing.` |
| Selective import of a name the module lacks | `use strings.{nope};` | `Module 'strings' has no 'nope' to import.` |
| Using a private class member from outside | `account.balance` | `Member 'balance' is private ...` |

Argument counts, names and primitive types are checked for your own functions, constructors and methods and for standard library functions written in Stratos. A function you define takes precedence over a built-in function of the same name. Classes are also checked against the interfaces they implement, and struct literals against the struct's fields. See [Object-Oriented Programming](/guide/oop).

The missing-return check understands code that always returns: an `if`/`else` chain or an exhaustive `when` whose every branch returns, and a `throw`, count as returning. A `loop` that contains a `break` does not, because the function can continue after it.

::: info Naming Convention
Use `val` by default for immutable values. Only use `var` when you need to reassign the variable. Immutable values lead to fewer bugs and more predictable code.
:::

## Primitive Types

Stratos has several built-in primitive types:

| Type | Description | Example |
|------|-------------|---------|
| `int` | Integer numbers | `42`, `-10`, `0` |
| `double` | Floating-point numbers | `3.14`, `-0.5`, `2.0` |
| `string` | Text values | `"Hello"`, `"World"` |
| `bool` | Boolean values | `true`, `false` |
| `char` | Single character | `'a'`, `'Z'` |

### Examples

```stratos
package main;

fn main() {
    // Integer operations
    val count: int = 100;
    val negative: int = -42;
    val zero: int = 0;

    // Floating-point operations
    val price: double = 19.99;
    val ratio: double = 0.75;
    val scientific: double = 1.5e10;

    // String operations
    val greeting: string = "Hello";
    val message: string = "Welcome to Stratos";
    val empty: string = "";

    // Boolean operations
    val isActive: bool = true;
    val hasAccess: bool = false;

    // Character
    val initial: char = 'S';
    val newline: char = '\n';
}
```

::: tip Type Inference
Stratos has powerful type inference. You don't always need to specify types explicitly - the compiler can figure them out from context.
:::

## Number Literals

Integers can be written in decimal, hexadecimal, binary, or octal. Underscores may be used
anywhere between digits to make long numbers readable. Floating-point literals accept an
exponent.

```stratos
val mask = 0xFF;             // hexadecimal: 255
val flags = 0b1010;          // binary: 10
val perms = 0o755;           // octal: 493
val population = 1_000_000;  // underscores are ignored: 1000000
val avogadro = 6.022e23;     // exponent
val tiny = 1.5e-3;           // 0.0015
```

## Arithmetic Operations

Stratos supports standard arithmetic operators:

```stratos
package main;

fn main() {
    val a = 10;
    val b = 3;

    // Basic operations
    val sum = a + b;         // 13
    val difference = a - b;  // 7
    val product = a * b;     // 30
    val quotient = a / b;    // 3 (integer division)
    val remainder = a % b;   // 1 (modulo)

    // With doubles
    val x = 10.0;
    val y = 3.0;
    val result = x / y;      // 3.33333
    val rest = 5.5 % 2.0;    // 1.5 (modulo works on doubles too)

    // Compound assignment
    var count = 10;
    count += 5;   // count = 15
    count -= 3;   // count = 12
    count *= 2;   // count = 24
    count /= 4;   // count = 6

    // Increment/Decrement
    count++;      // count = 7
    count--;      // count = 6
}
```

::: warning Integer Division
Division between two integers performs integer division (truncates the decimal part). Use doubles for precise decimal results.
:::

## Assignment Operators

A `var` can be updated in place with a compound assignment. Each one is shorthand for
applying the operator and assigning the result back.

| Operator | Meaning |
|----------|---------|
| `x += y` | `x = x + y` |
| `x -= y` | `x = x - y` |
| `x *= y` | `x = x * y` |
| `x /= y` | `x = x / y` |
| `x %= y` | `x = x % y` |
| `x++` | `x = x + 1` |
| `x--` | `x = x - 1` |

```stratos
var total = 10;
total += 5;   // 15
total -= 3;   // 12
total *= 2;   // 24
total /= 4;   // 6
total %= 4;   // 2

var count = 0;
count++;      // 1
count--;      // 0
```

`++` and `--` are statements, not expressions: `count++;` is valid on its own line, but
`val next = count++;` is not. The left-hand side must be something assignable: a variable,
a field, or an indexed element.

Assigning to a `val` is a compile error. The program is rejected before it runs:

```stratos
val limit = 10;
limit = 20;
```

```
[Error] main.st:2:1: Cannot assign to 'limit': it is declared with 'val'. Declare it with 'var' to change it.
```

## String Operations

### Concatenation

```stratos
package main;

fn main() {
    val firstName = "John";
    val lastName = "Doe";

    // String concatenation with +
    val fullName = firstName + " " + lastName;
    println(fullName);  // "John Doe"

    // With numbers
    val age = 30;
    val message = "Age: " + age;
    println(message);  // "Age: 30"
}
```

### String Interpolation

Stratos supports string interpolation using `$` for variables and `${...}` for expressions:

```stratos
package main;

fn main() {
    val name = "Alice";
    val age = 30;
    val x = 10;
    val y = 20;

    // Simple variable interpolation
    println("Hello, $name!");           // "Hello, Alice!"
    println("Age: $age years");         // "Age: 30 years"

    // Expression interpolation
    println("Sum: ${x + y}");           // "Sum: 30"
    println("Next year: ${age + 1}");   // "Next year: 31"
}
```

### Multi-line Strings

A string wrapped in three double quotes can span several lines. Line breaks are kept as
written.

```stratos
val poem = """Roses are red,
Violets are blue.""";
println(poem);
```

### Escape Sequences

| Escape | Meaning |
|--------|---------|
| `\n`, `\t`, `\r` | Newline, tab, carriage return |
| `\\`, `\"` | Backslash, double quote |
| `\$` | A literal dollar sign (no interpolation) |
| `\0`, `\b`, `\f` | NUL, backspace, form feed |
| `\e` | Escape character (for terminal colour codes) |
| `\xHH` | One byte given as two hex digits |
| `\uXXXX`, `\u{X...}` | A Unicode code point, stored as UTF-8 |

```stratos
println("name\tvalue");          // name	value
println("caf\u00e9 \x41");       // café A
println("Price: \$100");         // Price: $100
```

### Indexing

A string can be indexed like an array. The index is zero-based and the result is a single
character.

```stratos
val word = "stratos";
println(word[0]);  // s
println(word[3]);  // a
```

### String Methods

```stratos
package main;

use strings;

fn main() {
    val text = "Hello, Stratos!";

    // Common methods (using standard library)
    val upper = strings.toUpper(text);                  // "HELLO, STRATOS!"
    val lower = strings.toLower(text);                  // "hello, stratos!"
    val length = strings.length(text);                  // 15
    val contains = strings.contains(text, "Stratos");   // true
}
```

## Comparison Operators

```stratos
package main;

fn main() {
    val x = 10;
    val y = 20;

    // Equality
    val equal = x == y;          // false
    val notEqual = x != y;       // true

    // Relational
    val lessThan = x < y;        // true
    val lessOrEqual = x <= y;    // true
    val greaterThan = x > y;     // false
    val greaterOrEqual = x >= y; // false

    // With strings
    val str1 = "apple";
    val str2 = "banana";
    val result = str1 == str2;   // false
}
```

## Logical Operators

Stratos supports logical operators using both keyword and symbolic syntax:

```stratos
package main;

fn expensiveCheck() bool {
    println("expensiveCheck called");
    return true;
}

fn main() {
    val isAdult = true;
    val hasLicense = false;

    // AND operator (keyword syntax - recommended)
    val canDrive = isAdult and hasLicense;  // false

    // OR operator (keyword syntax - recommended)
    val canVote = isAdult or hasLicense;   // true

    // NOT operator
    val isMinor = not isAdult;              // false

    // Alternative symbolic syntax (also supported)
    val canDrive2 = isAdult && hasLicense;  // false (equivalent to 'and')
    val canVote2 = isAdult || hasLicense;   // true (equivalent to 'or')
    val isMinor2 = !isAdult;                // false (equivalent to 'not')

    // Complex expressions with keyword syntax
    val age = 25;
    val hasPermission = age >= 18 and (hasLicense or isAdult);

    // Short-circuit evaluation
    // 'and' stops if left side is false
    // 'or' stops if left side is true
    val result = false and expensiveCheck();  // expensiveCheck() not called
    val result2 = true or expensiveCheck();   // expensiveCheck() not called
}
```

::: tip Keyword Syntax Recommended
Use `and`, `or`, and `not` for better readability. The `&&`, `||`, and `!` operators are supported for compatibility but keywords are more readable and easier to understand.
:::

## Type Conversion

Stratos provides two operators for converting between types: `as` (forced cast) and `as?` (safe cast).

### Forced Cast (`as`)

Use `as` when you are sure the conversion will succeed. If the cast is invalid at runtime, the program will terminate with an error.

```stratos
package main;

fn main() {
    // Numeric conversions
    val pi = 3.14;
    val integerPi = pi as int;       // 3 (truncates)

    val count = 10;
    val doubleCount = count as double; // 10 (whole doubles print without a decimal part)

    // String conversions
    val strNum = "123";
    val num = strNum as int;         // 123

    // Boolean conversions
    val boolVal = true;
    val intVal = boolVal as int;     // 1
}
```

### Safe Cast (`as?`)

Use `as?` when the conversion might fail (e.g., parsing user input). The result is an Optional: `Some(value)` when the cast succeeds and `None` when it fails. Supply a fallback with `?:`, compare with `None`, or match it in a `when`.

```stratos
package main;

fn main() {
    val valid = "123" as? int;       // Some(123)
    val invalid = "abc" as? int;     // None

    println(invalid == None);        // true
    println(invalid ?: 0);           // 0 (fallback when the cast failed)

    // Check the result with `when` before using it
    when (valid) {
        Some(n) -> println("Valid number: ${n}");     // Valid number: 123
        None -> println("Invalid number format");
    }

    when (invalid) {
        Some(n) -> println("Valid number: ${n}");
        None -> println("Invalid number format");     // Invalid number format
    }
}
```

### Supported Conversions

| Source | Target | Behavior |
|--------|--------|----------|
| `int` | `double` | Promotion (1 -> 1.0) |
| `double` | `int` | Truncation (3.14 -> 3) |
| `string` | `int` | Parses integer, `as` raises a runtime error on failure, `as?` gives `Some(n)` or `None` |
| `string` | `double` | Parses float, `as` raises a runtime error on failure, `as?` gives `Some(x)` or `None` |
| `bool` | `int` | true -> 1, false -> 0 |
| `int` | `bool` | 0 -> false, non-zero -> true |
| `any` | `string` | String representation |

::: tip Safe vs Forced Cast
Use `as?` when parsing user input or dealing with data that might be invalid. Use `as` only when you're certain the conversion will succeed.
:::

::: warning Explicit Casting Required
Stratos requires explicit casting for most type conversions. This prevents accidental data loss and makes type conversions visible in your code.
:::

## Arrays

Arrays hold multiple values of the same type. Stratos supports array literal syntax with square brackets:

```stratos
package main;

fn main() {
    // Array literals with type annotations (recommended)
    val numbers: Array<int> = [1, 2, 3, 4, 5];
    val names: Array<string> = ["Alice", "Bob", "Charlie"];
    val scores: Array<double> = [95.5, 87.3, 92.0];

    // Type is inferred from first element
    val fruits = ["apple", "banana", "orange"];  // Array<string>
    val values = [10, 20, 30];                    // Array<int>

    // Access elements
    val first = numbers[0];   // 1
    val last = numbers[4];    // 5

    // Modify elements (if array is mutable)
    var mutableArray: Array<int> = [10, 20, 30];
    mutableArray[0] = 15;     // [15, 20, 30]

    // Array length
    val count = numbers.length();  // 5

    // Iterate over array
    for val num in numbers {
        println(num);
    }

    // Iterate with index
    for val i in 0..numbers.length() {
        println("Index " + i + ": " + numbers[i]);
    }
}
```

::: tip Element types
An array literal may mix types (`[1, "two", 3.5]`), but an array of one element type is easier to work with. Say what you mean with a type annotation:

```stratos
val items: Array<string> = ["apple", "banana", "orange"];
```
:::

### Arrays Are Values

Assigning an array to another variable, or passing it to a function, copies it. Changing the copy does not change the original:

```stratos
package main;

fn addNine(items: Array<int>) {
    items.push(9);
    println(items);  // [1, 2, 3, 9]
}

fn main() {
    val original = [1, 2, 3];
    var copy = original;
    copy.push(4);

    println(original);  // [1, 2, 3]
    println(copy);      // [1, 2, 3, 4]

    addNine(original);
    println(original);  // [1, 2, 3]
}
```

Maps behave the same way (see [Maps](/stdlib/maps)). Class instances are different: they are references, so two variables can refer to the same object. To get a changed array out of a function, return it.

Strings inside an array print with quotes: `println(["a", "b"]);` prints `["a", "b"]`.

::: info Array Indexing
Arrays in Stratos are zero-indexed, meaning the first element is at index 0. Accessing an index outside the array bounds will cause a runtime error.
:::

Maps follow the same rule: they are copied on assignment and when passed to a function. A `for` loop over a map visits its keys in sorted order. See [Maps](/stdlib/maps).

## Comments

```stratos
package main;

fn main() {
    // Single-line comment

    /*
       Multi-line comment
       Can span multiple lines
    */

    val x = 10;  // Inline comment

    /*
     * Documentation-style comment
     * Often used for function documentation
     */
}
```

## Complete Example

Here's a complete program demonstrating basic concepts:

```stratos
package main;

fn main() {
    // Variables
    val name = "Stratos";
    val version = 1.0;
    var counter = 0;

    // Arithmetic
    val a = 10;
    val b = 3;
    val sum = a + b;
    val product = a * b;

    // Output
    println("Language: " + name);
    println("Version: " + version);
    println("Sum: " + sum);
    println("Product: " + product);

    // Loop
    while (counter < 5) {
        println("Count: " + counter);
        counter++;
    }

    // Array
    val numbers = [1, 2, 3, 4, 5];
    var total = 0;

    for num in numbers {
        total = total + num;
    }

    println("Total: " + total);

    // Logical operators
    val isPositive = sum > 0;
    val isEven = sum % 2 == 0;
    val result = isPositive and not isEven;
    println("Positive and odd: " + result);
}
```

**Output:**
```
Language: Stratos
Version: 1
Sum: 13
Product: 30
Count: 0
Count: 1
Count: 2
Count: 3
Count: 4
Total: 15
Positive and odd: true
```

## Type System Quick Reference

| Category | Types | Description |
|----------|-------|-------------|
| Numeric | `int`, `double` | Whole and decimal numbers |
| Text | `string`, `char` | Text and single characters |
| Boolean | `bool` | True/false values |
| Collections | `Array<T>`, `Map<K,V>` | Ordered and key-value collections |
| Special | `void`, `Unit` | Absence of value |
| Optional | `Optional<T>` | Value that may or may not be present |
| Result | `Result<T, E>` | Success or error value |

### Low-Level Numeric Types

For performance-critical code, Stratos provides fixed-size numeric types:

| Type | Description | Range |
|------|-------------|-------|
| `i8`, `i16`, `i32`, `i64` | Signed integers | Various bit sizes |
| `u8`, `u16`, `u32`, `u64` | Unsigned integers | Various bit sizes |
| `f32`, `f64` | Floating point | Single/double precision |
| `isize`, `usize` | Platform-sized integers | Architecture dependent |

```stratos
val byte: u8 = 255;
val bigInt: i64 = 5000000000;
val precise: f64 = 3.14159265358979;
```

Integers are 64-bit: `val big: i64 = 5000000000;` works, and so does arithmetic on it. A value that does not fit the declared sized type is an error:

```
Runtime error: Value 300 does not fit in u8 (0..255), the declared type of 'b'
```

Unsigned 64-bit types hold their full range: `val big: u64 = 18446744073709551615;` works. A cast that does not fit is an error too (`300 as u8`), and the safe cast gives `None`: `300 as? u8`.

## Operator Precedence

Operators are evaluated in the following order (highest to lowest):

1. **Unary operators**: `++`, `--`, `!`, `not`, `-` (negation)
2. **Multiplicative**: `*`, `/`, `%`
3. **Additive**: `+`, `-`
4. **Relational**: `<`, `<=`, `>`, `>=`
5. **Equality**: `==`, `!=`
6. **Logical AND**: `and`, `&&`
7. **Logical OR**: `or`, `||`
8. **Assignment**: `=`, `+=`, `-=`, `*=`, `/=`

Use parentheses to override precedence:
```stratos
val result1 = 2 + 3 * 4;      // 14 (multiplication first)
val result2 = (2 + 3) * 4;    // 20 (addition first)
```

## Best Practices

::: tip Use val by Default
Prefer immutable variables (`val`) for better code clarity and fewer bugs. Only use `var` when you need mutability. Immutable code is easier to reason about and less prone to errors.
:::

::: tip Type Inference
Let the compiler infer types when possible. Use explicit types when it improves readability or when the type isn't obvious from context.
:::

::: tip Keyword Logical Operators
Use `and`, `or`, and `not` instead of `&&`, `||`, and `!` for better readability. The keywords make your code more self-documenting.
:::

::: warning Integer Division
Division between two integers performs integer division (truncates decimals). If you need decimal precision, convert at least one operand to `double`.
:::

::: warning Explicit Casting
Always use explicit casting (`as` or `as?`) when converting between types. This makes type conversions visible and prevents accidental data loss.
:::

::: tip Safe Casting
When parsing user input or handling potentially invalid data, use `as?` (safe cast) instead of `as` to avoid runtime crashes.
:::

## Next Steps

- [Functions](/guide/functions) - Learn about function definitions and lambdas
- [Control Flow](/guide/control-flow) - Conditionals and loops
- [Collections](/stdlib/collections) - Working with arrays, maps, and sets
- [Object-Oriented Programming](/guide/oop) - Classes and interfaces