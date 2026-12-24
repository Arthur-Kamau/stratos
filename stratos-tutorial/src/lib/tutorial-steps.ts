export interface TutorialStep {
    id: number;
    title: string;
    content: string;
    initialCode: string;
}

export const tutorialSteps: TutorialStep[] = [
    {
        id: 1,
        title: "Introduction",
        content: `
            <h3 class="text-lg font-semibold mb-2">Welcome to Stratos!</h3>
            <p class="mb-4">Stratos is a modern, statically-typed programming language designed for readability, safety, and powerful concurrency.</p>
            <p class="mb-4">Every Stratos file must start with a <code>package</code> declaration. In this example, we use <code>package main;</code>.</p>
            <p class="mb-4">The entry point of the program is the <code>main</code> function.</p>
            <p class="mb-4">Click the "Run" button to execute the code and see the output!</p>
        `,
        initialCode: `package main;

fn main() {
    println("Hello from Stratos!");
}`
    },
    {
        id: 2,
        title: "Basic Syntax",
        content: `
            <h3 class="text-lg font-semibold mb-2">Syntax Fundamentals</h3>
            <ul class="list-disc list-inside ml-2 mb-4 space-y-2">
                <li><strong>Semicolons:</strong> Every statement must end with a semicolon (<code>;</code>). This is mandatory!</li>
                <li><strong>Comments:</strong> Use <code>//</code> for single-line and <code>/* */</code> for multi-line comments.</li>
                <li><strong>Blocks:</strong> Braces <code>{ }</code> are required for all blocks (functions, loops, if-statements).</li>
                <li><strong>Printing:</strong> <code>println</code> prints a line. <code>print</code> prints without moving to a new line.</li>
            </ul>
            <p class="mb-4">Try removing a semicolon and see what happens!</p>
        `,
        initialCode: `package main;

fn main() {
    // This is a single-line comment
    /*
       This is a
       multi-line comment
    */

    val x = 10;
    val y = 20;

    println("Sum: " + (x + y));
}`
    },
    {
        id: 3,
        title: "Variables - Immutable (val)",
        content: `
            <h3 class="text-lg font-semibold mb-2">Immutable Variables</h3>
            <p class="mb-4">Stratos encourages immutability. Use <code>val</code> for variables that won't change.</p>
            <ul class="list-disc list-inside ml-2 mb-4 space-y-2">
                <li>A <code>val</code> is given its value once, where it is declared</li>
                <li>Safer and makes code more predictable</li>
                <li>Types can be inferred or explicitly declared</li>
            </ul>
            <p class="mb-4">Assigning to a <code>val</code> a second time is an error, and the program does not run. Remove the <code>//</code> in front of <code>name = "Other";</code> and run the code to see it:</p>
            <p class="mb-4"><code>Cannot assign to 'name': it is declared with 'val'. Declare it with 'var' to change it.</code></p>
            <p class="mb-4">Use <code>var</code> for anything that changes.</p>
        `,
        initialCode: `package main;

fn main() {
    // Immutable variables - type inferred
    val name = "Stratos";
    val age = 5;
    val isActive = true;

    // Immutable with explicit type
    val version: double = 1.5;

    // Remove the // on the next line and run: the program is rejected
    // name = "Other";

    println("Name: " + name);
    println("Age: " + age);
    println("Version: " + version);
    println("Active: " + isActive);
}`
    },
    {
        id: 4,
        title: "Variables - Mutable (var)",
        content: `
            <h3 class="text-lg font-semibold mb-2">Mutable Variables</h3>
            <p class="mb-4">Use <code>var</code> for variables that need to change values.</p>
            <ul class="list-disc list-inside ml-2 mb-4 space-y-2">
                <li>Can be reassigned after declaration</li>
                <li>Use sparingly - prefer <code>val</code> whenever possible</li>
                <li>Compound assignment: <code>+=</code>, <code>-=</code>, <code>*=</code>, <code>/=</code>, <code>%=</code></li>
                <li><code>count++;</code> and <code>count--;</code> add or subtract one. They are statements, not expressions.</li>
            </ul>
        `,
        initialCode: `package main;

fn main() {
    // Mutable variable
    var count = 0;

    // Reassign
    count = count + 1;
    println("Count: " + count);

    // Compound assignment: += -= *= /= %=
    count += 2;
    println("Count after += 2: " + count);
    count *= 10;
    println("Count after *= 10: " + count);

    // Increment and decrement (statements only)
    count++;
    count--;
    count--;
    println("Count after ++, --, --: " + count);

    // Another mutable variable
    var message = "Hello";
    message = message + " World!";
    println(message);
}`
    },
    {
        id: 5,
        title: "Primitive Types - Numbers",
        content: `
            <h3 class="text-lg font-semibold mb-2">Numeric Types</h3>
            <p class="mb-4">Stratos supports various numeric types:</p>
            <ul class="list-disc list-inside ml-2 mb-4 space-y-2">
                <li><code>int</code>: Signed integers (e.g., 42, -10)</li>
                <li><code>double</code>: Floating-point numbers (e.g., 3.14, -0.5)</li>
                <li><code>i8, i16, i32, i64</code>: Fixed-size signed integers</li>
                <li><code>u8, u16, u32, u64</code>: Fixed-size unsigned integers</li>
                <li><code>f32, f64</code>: Fixed-size floating-point numbers</li>
                <li>Integer literals can use <code>_</code> separators (<code>1_000_000</code>) and be written in hex (<code>0xFF</code>), binary (<code>0b1010</code>) or octal (<code>0o17</code>)</li>
            </ul>
        `,
        initialCode: `package main;

fn main() {
    // Integer types
    val intVal: int = 42;
    val i32Val: i32 = 1000;
    val u64Val: u64 = 1000000;

    // Floating-point
    val doubleVal: double = 3.14159;
    val f64Val: f64 = 2.718;

    println("Integer: " + intVal);
    println("i32: " + i32Val);
    println("u64: " + u64Val);
    println("Double: " + doubleVal);
    println("f64: " + f64Val);

    // Other ways to write integers
    val million = 1_000_000;
    val hex = 0xFF;
    val binary = 0b1010;
    val octal = 0o17;

    println("1_000_000: " + million);
    println("0xFF: " + hex);
    println("0b1010: " + binary);
    println("0o17: " + octal);
}`
    },
    {
        id: 6,
        title: "Strings & String Interpolation",
        content: `
            <h3 class="text-lg font-semibold mb-2">Text Types & Interpolation</h3>
            <p class="mb-4">Stratos has powerful string handling with interpolation:</p>
            <ul class="list-disc list-inside ml-2 mb-4 space-y-2">
                <li><code>string</code>: Text strings (double quotes)</li>
                <li><code>char</code>: Single characters (single quotes)</li>
                <li><strong>String Interpolation:</strong> Use <code>$variable</code> or <code>\${expression}</code> to embed values</li>
                <li>Concatenation with <code>+</code> operator also works</li>
                <li>Index a string with <code>name[0]</code> to get one character</li>
                <li>Triple-quoted strings (<code>"""..."""</code>) can span several lines</li>
            </ul>
        `,
        initialCode: `package main;

fn main() {
    val name = "Alice";
    val age = 30;
    val x = 10;
    val y = 20;

    // String interpolation with $
    println("Hello, $name!");
    println("You are $age years old");

    // Expression interpolation with \${}
    println("Sum: \${x + y}");
    println("Next year you'll be \${age + 1}");

    // Combining both
    println("$name's calculation: \${x * y}");

    // Character type
    val initial: char = 'A';
    println("Initial: " + initial);

    // Indexing a string gives one character (zero-based)
    println("First letter of $name: \${name[0]}");
    println("Length of $name: \${name.length()}");

    // Triple-quoted strings can span several lines
    val poem = """Roses are red,
Violets are blue.""";
    println(poem);
}`
    },
    {
        id: 7,
        title: "Primitive Types - Booleans",
        content: `
            <h3 class="text-lg font-semibold mb-2">Boolean Type</h3>
            <p class="mb-4">The <code>bool</code> type represents true/false values.</p>
            <ul class="list-disc list-inside ml-2 mb-4 space-y-2">
                <li><code>true</code> and <code>false</code> are boolean literals</li>
                <li>Supports logical operations: <code>&&</code> (and), <code>||</code> (or), <code>!</code> (not)</li>
                <li>Also supports keyword syntax: <code>and</code>, <code>or</code>, <code>not</code> (recommended)</li>
            </ul>
        `,
        initialCode: `package main;

fn main() {
    val isActive: bool = true;
    val hasPermission: bool = false;

    // Keyword syntax (recommended)
    val canAccess = isActive and hasPermission;
    val showMessage = isActive or hasPermission;
    val isInactive = not isActive;

    println("Can Access: $canAccess");
    println("Show Message: $showMessage");
    println("Is Inactive: $isInactive");

    // Symbol syntax also works
    val result = isActive && !hasPermission;
    println("Symbol syntax result: $result");
}`
    },
    {
        id: 8,
        title: "Type Casting",
        content: `
            <h3 class="text-lg font-semibold mb-2">Type Conversion</h3>
            <p class="mb-4">Stratos requires explicit type conversion. Two ways to cast:</p>
            <ul class="list-disc list-inside ml-2 mb-4 space-y-2">
                <li><strong>Forced Cast (<code>as</code>):</strong> Use when you are sure. Throws error if invalid.</li>
                <li><strong>Safe Cast (<code>as?</code>):</strong> Use when it might fail. Gives <code>Some(value)</code> on success and <code>None</code> on failure.</li>
                <li><strong>Default (<code>?:</code>):</strong> <code>value ?: fallback</code> takes the value out of a <code>Some</code>, or uses the fallback for <code>None</code>.</li>
            </ul>
        `,
        initialCode: `package main;

fn main() {
    val pi: double = 3.14159;

    // Forced cast (truncates)
    val rounded = pi as int;
    println("Rounded: $rounded");

    // Safe cast (success gives Some)
    val num = "123" as? int;
    println("Parsed: $num");

    // Safe cast (failure gives None)
    val invalid = "abc" as? int;
    println("Invalid result: $invalid");

    // ?: takes the value out, or uses the fallback for None
    println("Parsed value: \${num ?: 0}");
    println("With a default: \${invalid ?: -1}");

    // Int to double
    val intVal = 42;
    val doubleVal = intVal as double;
    println("Half as double: \${doubleVal / 5}");
}`
    },
    {
        id: 9,
        title: "Arithmetic Operations",
        content: `
            <h3 class="text-lg font-semibold mb-2">Basic Arithmetic</h3>
            <p class="mb-4">Supports all standard arithmetic operations.</p>
            <ul class="list-disc list-inside ml-2 mb-4 space-y-2">
                <li><code>+</code> Addition</li>
                <li><code>-</code> Subtraction</li>
                <li><code>*</code> Multiplication</li>
                <li><code>/</code> Division</li>
                <li><code>%</code> Modulo (remainder)</li>
            </ul>
            <p class="mb-4">Note: Division of integers truncates towards zero.</p>
        `,
        initialCode: `package main;

fn main() {
    val a = 10;
    val b = 3;

    println("Addition: \${a + b}");
    println("Subtraction: \${a - b}");
    println("Multiplication: \${a * b}");
    println("Division: \${a / b}");
    println("Modulo: \${a % b}");

    val x = 10.0;
    val y = 3.0;
    println("Float Division: \${x / y}");
}`
    },
    {
        id: 10,
        title: "Comparison Operations",
        content: `
            <h3 class="text-lg font-semibold mb-2">Comparisons</h3>
            <p class="mb-4">Compare values using relational operators:</p>
            <ul class="list-disc list-inside ml-2 mb-4 space-y-2">
                <li><code>==</code> Equal to</li>
                <li><code>!=</code> Not equal to</li>
                <li><code><</code> Less than</li>
                <li><code>></code> Greater than</li>
                <li><code><=</code> Less than or equal to</li>
                <li><code>>=</code> Greater than or equal to</li>
            </ul>
            <p class="mb-4">All of these work on strings as well. <code>&lt;</code> and <code>&gt;</code> compare strings in alphabetical order.</p>
        `,
        initialCode: `package main;

fn main() {
    val x = 5;
    val y = 10;

    println("$x == $y: \${x == y}");
    println("$x != $y: \${x != y}");
    println("$x < $y: \${x < y}");
    println("$x > $y: \${x > y}");
    println("$x <= $y: \${x <= y}");
    println("$x >= $y: \${x >= y}");

    // Strings compare the same way; < and > use alphabetical order
    val str1 = "apple";
    val str2 = "banana";
    println("'$str1' == '$str2': \${str1 == str2}");
    println("'$str1' != '$str2': \${str1 != str2}");
    println("'$str1' < '$str2': \${str1 < str2}");
    println("'$str1' > '$str2': \${str1 > str2}");
}`
    },
    {
        id: 11,
        title: "If Statements",
        content: `
            <h3 class="text-lg font-semibold mb-2">Conditional Statements</h3>
            <p class="mb-4">Use <code>if</code> statements for conditional execution.</p>
            <ul class="list-disc list-inside ml-2 mb-4 space-y-2">
                <li>Simple if statement</li>
                <li>If-else statements</li>
                <li>If-else if chains</li>
                <li>If expressions return a value: <code>if (cond) a else b</code> (the parentheses are required here)</li>
            </ul>
        `,
        initialCode: `package main;

fn main() {
    val score = 85;

    if (score >= 90) {
        println("A Grade");
    } else if (score >= 80) {
        println("B Grade");
    } else if (score >= 70) {
        println("C Grade");
    } else {
        println("Need Improvement");
    }

    // If as expression (returns value)
    val status = if (score >= 70) "Passed" else "Failed";
    println("Status: $status");

    // Using logical operators
    val hasBonus = score >= 80 and score < 90;
    println("Has bonus: $hasBonus");
}`
    },
    {
        id: 12,
        title: "While Loops",
        content: `
            <h3 class="text-lg font-semibold mb-2">While Loop</h3>
            <p class="mb-4">Loop while a condition is true.</p>
            <ul class="list-disc list-inside ml-2 mb-4 space-y-2">
                <li>Execute code repeatedly while condition is true</li>
                <li>Can use <code>break</code> to exit early</li>
                <li>Can use <code>continue</code> to skip to next iteration</li>
                <li><code>loop { ... }</code> repeats until a <code>break</code></li>
            </ul>
        `,
        initialCode: `package main;

fn main() {
    var count = 1;

    while (count <= 5) {
        println("Count: $count");
        count++;
    }

    println("Loop finished!");

    // continue skips the rest of this iteration
    var n = 0;
    while (n < 6) {
        n++;
        if (n % 2 == 0) {
            continue;
        }
        println("Odd: $n");
    }

    // loop repeats until break
    var i = 0;
    loop {
        i++;
        if (i > 3) {
            break;
        }
        println("i = $i");
    }
}`
    },
    {
        id: 13,
        title: "For Loops",
        content: `
            <h3 class="text-lg font-semibold mb-2">For Loop</h3>
            <p class="mb-4">Loop over ranges or collections.</p>
            <ul class="list-disc list-inside ml-2 mb-4 space-y-2">
                <li><code>for i in 1..5</code> counts 1 to 4: <code>..</code> leaves out the end</li>
                <li><code>for i in 1..=5</code> counts 1 to 5: <code>..=</code> includes the end</li>
                <li><code>for i in 0..=10 step 2</code> counts in steps</li>
                <li><code>for i in 5 downTo 1</code> counts down and includes both ends; add <code>step n</code> for bigger steps</li>
                <li>No parentheses around <code>i in 1..5</code></li>
                <li>Works with arrays and other collections</li>
            </ul>
        `,
        initialCode: `package main;

fn main() {
    println("1..5 stops before 5:");
    for i in 1..5 {
        println("i: $i");
    }

    println("\\n1..=5 includes 5:");
    for i in 1..=5 {
        println("i: $i");
    }

    println("\\nOver an array:");
    val fruits = ["apple", "banana", "cherry"];
    for fruit in fruits {
        println("fruit: $fruit");
    }

    println("\\nCounting by twos:");
    for j in 0..=10 step 2 {
        println("j: $j");
    }

    println("\\nReverse counting:");
    for k in 5 downTo 1 {
        println("k: $k");
    }

    println("\\nDown in steps of 5:");
    for m in 20 downTo 0 step 5 {
        println("m: $m");
    }
}`
    },
    {
        id: 14,
        title: "When Expressions",
        content: `
            <h3 class="text-lg font-semibold mb-2">Pattern Matching</h3>
            <p class="mb-4">The <code>when</code> expression is a powerful pattern matching construct.</p>
            <ul class="list-disc list-inside ml-2 mb-4 space-y-2">
                <li>Match against values; each arm ends with a semicolon</li>
                <li>Several values in one arm: <code>2, 3 -&gt; ...</code></li>
                <li>Default case with <code>else</code>. A <code>when</code> used as a value must have one; without it the program does not run</li>
                <li>Guards: name the value, then test it, as in <code>n if n &lt; 13 -&gt; ...</code></li>
                <li>Ranges: <code>in 80..90</code> leaves out 90, <code>in 90..=100</code> includes 100</li>
            </ul>
        `,
        initialCode: `package main;

fn main() {
    val x = 5;

    // when as an expression: each arm ends with a semicolon
    val message = when (x) {
        1 -> "One";
        2, 3 -> "Two or three";
        5 -> "Five";
        else -> "Other";
    };

    println("Number: $x");
    println("Message: $message");

    // Guards: bind the value to a name, then test it with if
    val age = 25;
    val category = when (age) {
        n if n < 13 -> "Child";
        n if n < 20 -> "Teenager";
        n if n < 65 -> "Adult";
        else -> "Senior";
    };

    println("Age $age is: $category");

    // Ranges: .. excludes the end, ..= includes it
    val score = 90;
    val grade = when (score) {
        in 90..=100 -> "A";
        in 80..90 -> "B";
        else -> "C or below";
    };

    println("Score $score is grade: $grade");

    // when as a statement
    when (grade) {
        "A" -> println("Excellent!");
        else -> println("Keep going!");
    }
}`
    },
    {
        id: 15,
        title: "Function Basics",
        content: `
            <h3 class="text-lg font-semibold mb-2">Function Declaration</h3>
            <p class="mb-4">Define functions with <code>fn</code> keyword.</p>
            <ul class="list-disc list-inside ml-2 mb-4 space-y-2">
                <li>Function name with parameters</li>
                <li>Return type after parameters</li>
                <li>Function body with <code>return</code> statement</li>
                <li>Single-expression functions with <code>=&gt;</code> syntax</li>
            </ul>
        `,
        initialCode: `package main;

// Function with parameters and return type
fn add(a: int, b: int) int {
    return a + b;
}

// Single-expression function
fn square(x: int) int => x * x;

// Function without return value
fn greet(name: string) {
    println("Hello, $name!");
}

fn main() {
    val sum = add(5, 3);
    println("5 + 3 = $sum");

    val squared = square(4);
    println("4 squared = $squared");

    greet("Stratos");
}`
    },
    {
        id: 16,
        title: "Function Parameters",
        content: `
            <h3 class="text-lg font-semibold mb-2">Parameter Types</h3>
            <p class="mb-4">Functions support various parameter types.</p>
            <ul class="list-disc list-inside ml-2 mb-4 space-y-2">
                <li>Basic parameter types with type annotations</li>
                <li>Default parameters with <code>=</code></li>
                <li>Named arguments: <code>greet(greeting: "Hi", name: "Bob")</code></li>
                <li>Variadic parameters with <code>...</code></li>
                <li>Spread an array into a variadic parameter: <code>sum(...numbers)</code></li>
            </ul>
        `,
        initialCode: `package main;

// Default parameters
fn greet(name: string, greeting: string = "Hello") {
    println("$greeting, $name!");
}

// Variadic parameters
fn sum(...numbers: int) int {
    var total = 0;
    for num in numbers {
        total += num;
    }
    return total;
}

fn main() {
    greet("Alice");
    greet("Bob", "Hi");

    // Named arguments can be given in any order
    greet(greeting: "Welcome", name: "Charlie");

    val result = sum(1, 2, 3, 4, 5);
    println("Sum: $result");

    // Spread an array into a variadic parameter
    val more = [10, 20, 30];
    println("Sum of array: \${sum(...more)}");
}`
    },
    {
        id: 17,
        title: "The Pipe Operator",
        content: `
            <h3 class="text-lg font-semibold mb-2">Function Chaining</h3>
            <p class="mb-4">The <code>|></code> operator lets you chain function calls left-to-right.</p>
            <ul class="list-disc list-inside ml-2 mb-4 space-y-2">
                <li>Improves readability of nested calls</li>
                <li>Data flows from left to right</li>
                <li>Alternative to deeply nested function calls</li>
                <li>The piped value becomes the first argument: <code>5 |&gt; add(10)</code> calls <code>add(5, 10)</code></li>
            </ul>
        `,
        initialCode: `package main;

fn increment(x: int) int => x + 1;
fn twice(x: int) int => x * 2;
fn square(x: int) int => x * x;
fn add(x: int, y: int) int => x + y;

fn main() {
    val num = 5;

    // Traditional nested calls (hard to read)
    val result1 = square(twice(increment(num)));

    // Pipe operator (much clearer!)
    val result2 = num
        |> increment()
        |> twice()
        |> square();

    println("Input: $num");
    println("Nested calls: $result1");
    println("Piped: $result2");

    // The parentheses can be left out
    println("Without parentheses: \${num |> increment |> twice}");

    // The piped value becomes the first argument
    println("5 |> add(10): \${num |> add(10)}");
}`
    },
    {
        id: 18,
        title: "Lambda Functions",
        content: `
            <h3 class="text-lg font-semibold mb-2">Anonymous Functions</h3>
            <p class="mb-4">Lambda functions are anonymous functions created with <code>=></code> syntax.</p>
            <ul class="list-disc list-inside ml-2 mb-4 space-y-2">
                <li>Simple lambdas: <code>(x) => x * 2</code></li>
                <li>Multiple parameters: <code>(a, b) => a + b</code></li>
                <li>Block body: <code>(x) => { ... return value; }</code></li>
                <li>With parameter types: <code>(x: int) => x * x</code></li>
                <li>With a return type as well: <code>(a: int, b: int) double => (a + b) / 2.0</code></li>
                <li>Functions are values: pass a lambda or a named function to a parameter of type <code>fn(int) int</code></li>
                <li>Closures capture variables from surrounding scope</li>
            </ul>
        `,
        initialCode: `package main;

fn triple(x: int) int {
    return x * 3;
}

fn applyTwice(f: fn(int) int, value: int) int {
    return f(f(value));
}

fn main() {
    // Simple lambda
    val twice = (x) => x * 2;
    println("Twice 5: \${twice(5)}");

    // Multiple parameters
    val add = (a, b) => a + b;
    println("5 + 3: \${add(5, 3)}");

    // With parameter types
    val square = (x: int) => x * x;
    println("4 squared: \${square(4)}");

    // With a return type as well
    val average = (a: int, b: int) double => (a + b) / 2.0;
    println("Average of 3 and 4: \${average(3, 4)}");

    // Closure (captures outer variable)
    val factor = 10;
    val multiply = (x) => x * factor;
    println("7 * $factor = \${multiply(7)}");

    // Block body with return
    val factorial = (n) => {
        var result = 1;
        for i in 1..=n {
            result *= i;
        }
        return result;
    };

    println("5! = \${factorial(5)}");

    // Lambdas as arguments
    val numbers = [1, 2, 3, 4, 5];
    println("Doubled: \${numbers.map((x) => x * 2)}");
    println("Even: \${numbers.filter((x) => x % 2 == 0)}");

    // A named function is a value too
    println("Square twice: \${applyTwice(square, 3)}");
    println("Triple twice: \${applyTwice(triple, 3)}");
}`
    },
    {
        id: 19,
        title: "Arrays",
        content: `
            <h3 class="text-lg font-semibold mb-2">Array Basics</h3>
            <p class="mb-4">Arrays store multiple values of the same type.</p>
            <ul class="list-disc list-inside ml-2 mb-4 space-y-2">
                <li>Array literals: <code>[1, 2, 3]</code></li>
                <li>Type annotations: <code>Array&lt;int&gt;</code>; an element of another type is an error, and the program does not run</li>
                <li>Index access: <code>arr[0]</code> (zero-based)</li>
                <li>Length: <code>arr.length()</code></li>
            </ul>
        `,
        initialCode: `package main;

fn main() {
    // Array literal with type annotation
    val numbers: Array<int> = [1, 2, 3, 4, 5];

    // Every element must match the declared type: this line would be rejected
    // val mixed: Array<int> = [1, 2, "three"];

    // Type inferred array
    val names = ["Alice", "Bob", "Charlie"];

    println("First number: \${numbers[0]}");
    println("Second name: \${names[1]}");
    println("Array length: \${numbers.length()}");

    // Loop through array
    println("\\nAll numbers:");
    for num in numbers {
        println("  $num");
    }

    // Loop with index
    println("\\nNames with index:");
    for i in 0..names.length() {
        println("  $i: \${names[i]}");
    }
}`
    },
    {
        id: 20,
        title: "Destructuring",
        content: `
            <h3 class="text-lg font-semibold mb-2">Destructuring Assignment</h3>
            <p class="mb-4">Extract multiple values from arrays or ranges at once.</p>
            <ul class="list-disc list-inside ml-2 mb-4 space-y-2">
                <li>Array destructuring: <code>val (a, b, c) = [1, 2, 3]</code></li>
                <li>Range destructuring: <code>val (x, y, z) = 1..4</code></li>
                <li>Mutable destructuring with <code>var</code></li>
            </ul>
        `,
        initialCode: `package main;

fn main() {
    // Array destructuring
    val numbers = [10, 20, 30];
    val (a, b, c) = numbers;

    println("a = $a");
    println("b = $b");
    println("c = $c");

    // Range destructuring
    val (first, second, third) = 1..4;
    println("\\nFrom range: $first, $second, $third");

    // Partial destructuring (extra elements ignored)
    val coords = [100, 200, 300, 400];
    val (x, y) = coords;
    println("\\nFirst two: x=$x, y=$y");

    // Mutable destructuring
    var (m, n) = [5, 10];
    m = m * 2;
    println("\\nMutable m = $m");
}`
    },
    {
        id: 21,
        title: "Maps",
        content: `
            <h3 class="text-lg font-semibold mb-2">Key-Value Pairs</h3>
            <p class="mb-4">Maps store key-value pairs. Write one with braces: <code>{"key": value}</code>.</p>
            <ul class="list-disc list-inside ml-2 mb-4 space-y-2">
                <li>Type annotation: <code>Map&lt;string, int&gt;</code></li>
                <li>Add or replace entries with <code>map[key] = value</code> or <code>.set(key, value)</code></li>
                <li>Get a value with <code>map[key]</code> when you know the key is there</li>
                <li><code>.get(key)</code> gives an Optional: <code>Some(value)</code>, or <code>None</code> for a missing key. Add <code>?: fallback</code> to get a plain value</li>
                <li>Check existence with <code>.has(key)</code>; remove an entry with <code>.remove(key)</code></li>
                <li><code>.size()</code> counts the entries; <code>.keys()</code> and <code>.values()</code> return arrays</li>
                <li><code>for key in map</code> goes through the keys</li>
                <li>Keys can be strings or integers</li>
            </ul>
            <p class="mb-4">A map goes through its keys in sorted order, not in the order you added them.</p>
        `,
        initialCode: `package main;

fn main() {
    // A map literal: keys on the left, values on the right
    val scores: Map<string, int> = {"Alice": 90, "Bob": 85};

    // Add or replace entries
    scores["Charlie"] = 88;
    scores.set("Dana", 72);

    // Get values
    println("Alice's score: \${scores["Alice"]}");

    // .get() gives an Optional: Some(value), or None for a missing key
    println("Dana's score: \${scores.get("Dana")}");
    println("Eve's score: \${scores.get("Eve")}");
    println("Eve's score or 0: \${scores.get("Eve") ?: 0}");

    // Check if key exists
    println("Bob exists: \${scores.has("Bob")}");
    println("Eve exists: \${scores.has("Eve")}");

    // Remove an entry
    scores.remove("Bob");
    println("Bob exists now: \${scores.has("Bob")}");

    // Map size
    println("Number of entries: \${scores.size()}");

    // Iterate over the keys
    println("\\nAll scores:");
    for name in scores {
        println("  $name: \${scores[name]}");
    }

    // Keys can be integers too
    val rooms = {101: "Lab", 102: "Library"};
    println("\\nRoom 102: \${rooms[102]}");

    // Print the whole map
    println("$scores");
}`
    },
    {
        id: 22,
        title: "Optional Types",
        content: `
            <h3 class="text-lg font-semibold mb-2">Handling Missing Values</h3>
            <p class="mb-4"><code>Optional&lt;T&gt;</code> represents a value that may or may not be present.</p>
            <ul class="list-disc list-inside ml-2 mb-4 space-y-2">
                <li><code>Some(value)</code> - Create with a value</li>
                <li><code>None</code> - No value</li>
                <li>Pattern match with <code>when</code>: <code>Some(name) -&gt; ...</code> and <code>None -&gt; ...</code>. A <code>when</code> used as a value needs both arms, or an <code>else</code></li>
                <li>Reading a field of an Optional is an error until you have checked it: after <code>if (user != None)</code> or <code>if (user.isSome())</code>, <code>user.name</code> is allowed</li>
                <li><code>.unwrap()</code>, <code>.unwrapOr(default)</code> - Get the value</li>
                <li><code>optional?.field</code> - Read a field only when there is a value; otherwise the result is <code>None</code></li>
                <li><code>optional ?: fallback</code> - Use the fallback when there is no value</li>
                <li><code>optional ?: return ...</code> - Leave the function when there is no value (<code>throw</code>, <code>break</code> and <code>continue</code> work too)</li>
            </ul>
        `,
        initialCode: `package main;

struct User {
    name: string;
    email: string;
}

fn findUser(id: int) Optional<User> {
    if (id == 1) {
        return Some(User { name: "Alice", email: "alice@example.com" });
    } else if (id == 2) {
        return Some(User { name: "Bob", email: "bob@example.com" });
    }
    return None;
}

fn describe(id: int) string {
    // Pattern matching with when
    return when (findUser(id)) {
        Some(user) -> "User $id is \${user.name}";
        None -> "User $id not found";
    };
}

// ?: can also leave the function when there is no value
fn greeting(id: int) string {
    val user = findUser(id) ?: return "Nobody has id $id";
    return "Hello, \${user.name}!";
}

fn main() {
    println(describe(1));
    println(describe(2));
    println(describe(99));

    // An Optional may be None, so user1.name alone is rejected.
    // Check first; inside the if, user1 is known to hold a value
    val user1 = findUser(1);
    if (user1 != None) {
        println("Found: \${user1.name}");
    }

    // ?. reads a field only when there is a value
    // ?: gives the value to use when there is none
    println("Email of 2: \${findUser(2)?.email ?: "unknown"}");
    println("Email of 99: \${findUser(99)?.email ?: "unknown"}");

    println(greeting(1));
    println(greeting(99));

    // unwrapOr does the same for a whole value
    val guest = User { name: "Guest", email: "" };
    println("Name: \${findUser(99).unwrapOr(guest).name}");
}`
    },
    {
        id: 23,
        title: "Result Types",
        content: `
            <h3 class="text-lg font-semibold mb-2">Error Handling with Result</h3>
            <p class="mb-4"><code>Result&lt;T, E&gt;</code> represents success or failure.</p>
            <ul class="list-disc list-inside ml-2 mb-4 space-y-2">
                <li><code>Ok(value)</code> - Create success</li>
                <li><code>Err(message)</code> - Create error</li>
                <li>Pattern match with <code>Ok(value)</code> and <code>Err(error)</code></li>
                <li><code>expect result else { ... }</code> gives the value of an <code>Ok</code>, or runs the block on <code>Err</code>. The block must leave, for example with <code>return</code></li>
                <li><code>expect result else (problem) { ... }</code> also names what went wrong, here the value inside the <code>Err</code></li>
                <li><code>.isOk()</code>, <code>.isErr()</code>, <code>.unwrapOr(default)</code> - Check and get the value</li>
                <li>More explicit than exceptions</li>
            </ul>
        `,
        initialCode: `package main;

fn divide(a: int, b: int) Result<int, string> {
    if (b == 0) {
        return Err("Division by zero");
    }
    return Ok(a / b);
}

fn show(a: int, b: int) {
    // Pattern matching
    when (divide(a, b)) {
        Ok(value) -> println("$a / $b = $value");
        Err(error) -> println("$a / $b failed: $error");
    }
}

// expect unwraps an Ok value, or runs the else block on Err
fn half(n: int) int {
    val result = expect divide(n, 2) else {
        return 0;
    };
    return result;
}

// else (name) also tells you what went wrong
fn ratio(a: int, b: int) string {
    val value = expect divide(a, b) else (problem) {
        return "No ratio: $problem";
    };
    return "Ratio: $value";
}

fn main() {
    show(10, 2);
    show(10, 0);
    show(20, 4);

    println("Half of 8: \${half(8)}");
    println(ratio(8, 2));
    println(ratio(8, 0));

    // Check a Result, or take its value with a fallback
    val good = divide(9, 3);
    val bad = divide(9, 0);
    println("good.isOk(): \${good.isOk()}");
    println("bad.isErr(): \${bad.isErr()}");
    println("good.unwrapOr(-1): \${good.unwrapOr(-1)}");
    println("bad.unwrapOr(-1): \${bad.unwrapOr(-1)}");
}`
    },
    {
        id: 24,
        title: "Try-Catch",
        content: `
            <h3 class="text-lg font-semibold mb-2">Exception Handling</h3>
            <p class="mb-4">Use <code>try-catch</code> blocks for exception-style error handling.</p>
            <ul class="list-disc list-inside ml-2 mb-4 space-y-2">
                <li>Wrap risky code in <code>try { ... }</code></li>
                <li>Catch errors with <code>catch (e) { ... }</code></li>
                <li><code>catch (e: NotFound)</code> catches only that type; several <code>catch</code> clauses are tried in order</li>
                <li>Throw errors with <code>throw Error("message")</code></li>
                <li>Make your own error type with <code>class NotFound : Error</code>; <code>super(message)</code> sets its message</li>
                <li><code>catch (e: Error)</code> also catches every class that extends <code>Error</code>, so put the specific clause first</li>
                <li>Dividing by zero throws an <code>Error</code> that you can catch</li>
                <li><code>finally { ... }</code> runs whether or not an error was thrown</li>
                <li>An error that nothing catches stops the program and prints the chain of calls that led to it</li>
            </ul>
        `,
        initialCode: `package main;

// Your own error type: a class that extends Error
class NotFound : Error {
    pub val what: string;

    constructor(what: string) {
        // The parent constructor sets the message
        super("Could not find $what");
        this.what = what;
    }
}

fn share(total: int, people: int) int {
    if (people < 0) {
        throw Error("People cannot be negative!");
    }
    if (total == 0) {
        throw NotFound("anything to share");
    }
    // Dividing by zero throws an Error by itself
    return total / people;
}

fn attempt(total: int, people: int) {
    try {
        println("Each gets: \${share(total, people)}");
    } catch (e: NotFound) {
        println("Nothing found: \${e.message}");
    } catch (e: Error) {
        println("Caught error: \${e.message}");
    } finally {
        println("  (finally always runs)");
    }
}

fn main() {
    attempt(100, 4);
    attempt(100, -5);
    attempt(100, 0);
    attempt(0, 4);

    println("Program continues...");
}`
    },
    {
        id: 25,
        title: "Modules & Imports",
        content: `
            <h3 class="text-lg font-semibold mb-2">Package System</h3>
            <p class="mb-4">Code is organized into packages and modules.</p>
            <ul class="list-disc list-inside ml-2 mb-4 space-y-2">
                <li><code>package name;</code> declares the current package</li>
                <li><code>use name;</code> imports a module</li>
                <li><code>use strings as str;</code> gives the module a shorter name</li>
                <li><code>use time.{date, isLeapYear};</code> brings chosen names in, to use without a prefix</li>
                <li>Standard library: <code>math</code>, <code>strings</code>, <code>time</code>, <code>json</code>, <code>log</code>, <code>io</code>, <code>collections</code> (lists, sets, queues and stacks: <code>listOf</code>, <code>setOf</code>, <code>newQueue</code>, <code>newStack</code>), etc.</li>
                <li>Access with <code>module.function()</code> syntax</li>
            </ul>
        `,
        initialCode: `package main;

use math;
use strings as str;
use time.{date, isLeapYear, DateOnly};

fn main() {
    // Math module
    val root = math.sqrt(16.0);
    println("sqrt(16) = $root");
    println("max(3, 7) = \${math.max(3, 7)}");

    // Strings module, under the shorter name str
    println("Uppercase: \${str.toUpper("hello")}");
    println("Repeated: \${str.repeat("ab", 3)}");

    // Names picked out of the time module need no prefix
    val launch = date(2024, 2, 29);
    println("Launch day: \${launch.format(DateOnly)}");
    println("Written out: \${launch.format("Monday, January 2, 2006")}");
    println("Leap year: \${isLeapYear(2024)}");

    println("\\nModules are powerful!");
}`
    },
    {
        id: 26,
        title: "Math Module",
        content: `
            <h3 class="text-lg font-semibold mb-2">Mathematical Functions</h3>
            <p class="mb-4">The <code>math</code> module provides common math functions.</p>
            <ul class="list-disc list-inside ml-2 mb-4 space-y-2">
                <li><code>sqrt</code>, <code>pow</code>, <code>abs</code> - Basic math</li>
                <li><code>sin</code>, <code>cos</code>, <code>tan</code> - Trigonometry</li>
                <li><code>exp</code>, <code>log</code>, <code>log10</code> - Exponential/logarithmic</li>
                <li><code>max</code>, <code>min</code>, <code>floor</code>, <code>ceil</code></li>
            </ul>
        `,
        initialCode: `package main;

use math;

fn main() {
    println("=== Basic Math ===");
    println("sqrt(16): \${math.sqrt(16.0)}");
    println("pow(2, 8): \${math.pow(2.0, 8.0)}");
    println("abs(-42): \${math.abs(-42)}");

    println("\\n=== Trigonometry ===");
    println("sin(0): \${math.sin(0.0)}");
    println("cos(0): \${math.cos(0.0)}");

    println("\\n=== Comparison ===");
    println("max(5, 3): \${math.max(5, 3)}");
    println("min(5, 3): \${math.min(5, 3)}");

    println("\\n=== Rounding ===");
    println("floor(3.7): \${math.floor(3.7)}");
    println("ceil(3.2): \${math.ceil(3.2)}");
    println("round(3.5): \${math.round(3.5)}");
}`
    },
    {
        id: 27,
        title: "Strings Module",
        content: `
            <h3 class="text-lg font-semibold mb-2">String Operations</h3>
            <p class="mb-4">The <code>strings</code> module provides string manipulation functions.</p>
            <ul class="list-disc list-inside ml-2 mb-4 space-y-2">
                <li><code>toUpper</code>, <code>toLower</code> - Case conversion</li>
                <li><code>trim</code>, <code>length</code> - Whitespace and size</li>
                <li><code>contains</code>, <code>indexOf</code> - Searching</li>
                <li><code>split</code>, <code>replace</code> (every occurrence), <code>replaceFirst</code> (only the first) - Manipulation</li>
            </ul>
        `,
        initialCode: `package main;

use strings;

fn main() {
    val text = "  Hello, Stratos!  ";

    println("Original: '$text'");
    println("Trimmed: '\${strings.trim(text)}'");
    println("Upper: '\${strings.toUpper(text)}'");
    println("Lower: '\${strings.toLower(text)}'");
    println("Length: \${strings.length(text)}");

    println("\\n=== Searching ===");
    println("Contains 'Stratos': \${strings.contains(text, "Stratos")}");
    println("Contains 'Python': \${strings.contains(text, "Python")}");
    println("Index of 'Stratos': \${strings.indexOf(text, "Stratos")}");

    println("\\n=== Replace ===");
    println(strings.replace("Hello, Stratos!", "Stratos", "World"));
    // replace changes every occurrence, replaceFirst only the first
    println(strings.replace("2024-01-15", "-", "/"));
    println(strings.replaceFirst("2024-01-15", "-", "/"));

    println("\\n=== Split ===");
    val csv = "apple,banana,orange";
    val parts = strings.split(csv, ",");
    for part in parts {
        println("  - $part");
    }
}`
    },
    {
        id: 28,
        title: "Classes - Basic",
        content: `
            <h3 class="text-lg font-semibold mb-2">Class Basics</h3>
            <p class="mb-4">Classes define blueprints for objects.</p>
            <ul class="list-disc list-inside ml-2 mb-4 space-y-2">
                <li>Fields hold data (<code>val</code> or <code>var</code>) and can have a starting value: <code>var count: int = 0;</code></li>
                <li>Constructor initializes new instances</li>
                <li>Methods define behavior</li>
                <li>Use <code>this</code> to reference current instance</li>
                <li>Fields and methods are private to the class unless marked <code>pub</code></li>
                <li>Using a private member from outside the class is an error, and the program does not run</li>
            </ul>
        `,
        initialCode: `package main;

class Person {
    // pub members can be used from outside the class
    pub val name: string;

    // Without pub, a field is private to the class
    var age: int;

    // A field can have a starting value
    var birthdays: int = 0;

    constructor(name: string, age: int) {
        this.name = name;
        this.age = age;
    }

    // Without pub, a method is private too: only the class can call it
    fn title() string {
        return if (this.age >= 18) "adult" else "child";
    }

    pub fn greet() {
        println("Hello, I'm \${this.name}, an \${this.title()}!");
    }

    pub fn isAdult() bool {
        return this.age >= 18;
    }

    pub fn haveBirthday() {
        this.age += 1;
        this.birthdays++;
        println("\${this.name} is now \${this.age}!");
    }

    pub fn birthdaysSeen() int {
        return this.birthdays;
    }
}

fn main() {
    val person = Person("Alice", 25);
    person.greet();
    println("Name: \${person.name}");
    println("Is adult: \${person.isAdult()}");
    person.haveBirthday();
    println("Birthdays seen: \${person.birthdaysSeen()}");

    // age and title() are private: these lines would be rejected
    // println(person.age);
    // println(person.title());
}`
    },
    {
        id: 29,
        title: "Interfaces",
        content: `
            <h3 class="text-lg font-semibold mb-2">Interfaces</h3>
            <p class="mb-4">Interfaces define contracts that classes must implement.</p>
            <ul class="list-disc list-inside ml-2 mb-4 space-y-2">
                <li>Define method signatures without implementation</li>
                <li>Classes implement with <code>: InterfaceName</code>, or several with <code>: Shape, Named</code></li>
                <li>Enables polymorphism</li>
                <li>A function that takes the interface accepts any class that implements it</li>
                <li>With a parent class as well, name the parent first: <code>class Book : Item, Named, Priced</code></li>
            </ul>
        `,
        initialCode: `package main;

interface Shape {
    fn area() double;
    fn describe() string;
}

interface Named {
    fn name() string;
}

// A class can implement several interfaces
class Circle : Shape, Named {
    val radius: double;

    constructor(radius: double) {
        this.radius = radius;
    }

    pub fn area() double {
        return 3.14159 * this.radius * this.radius;
    }

    pub fn describe() string {
        return "Circle with radius \${this.radius}";
    }

    pub fn name() string {
        return "circle";
    }
}

class Rectangle : Shape, Named {
    val width: double;
    val height: double;

    constructor(width: double, height: double) {
        this.width = width;
        this.height = height;
    }

    pub fn area() double {
        return this.width * this.height;
    }

    pub fn describe() string {
        return "Rectangle \${this.width}x\${this.height}";
    }

    pub fn name() string {
        return "rectangle";
    }
}

// Works with anything that is a Shape
fn report(shape: Shape) {
    println("\${shape.describe()}: area = \${shape.area()}");
}

// Works with anything that is Named
fn label(thing: Named) string {
    return "a \${thing.name()}";
}

fn main() {
    val circle = Circle(5.0);
    val rect = Rectangle(4.0, 6.5);

    report(circle);
    report(rect);

    println("This is \${label(circle)}");
    println("This is \${label(rect)}");
}`
    },
    {
        id: 30,
        title: "Inheritance",
        content: `
            <h3 class="text-lg font-semibold mb-2">Class Inheritance</h3>
            <p class="mb-4">Classes can inherit from other classes.</p>
            <ul class="list-disc list-inside ml-2 mb-4 space-y-2">
                <li>Extend with <code>class Child : Parent</code></li>
                <li>Call the parent constructor with <code>super(...)</code></li>
                <li>The child has the parent's fields and methods</li>
                <li>Override methods to customize behavior; <code>super.method()</code> calls the parent's version</li>
                <li>Mark an overriding method with <code>override</code>: it is then an error if no parent has a method with that name</li>
                <li>A child object can be used wherever the parent type is expected</li>
            </ul>
        `,
        initialCode: `package main;

class Animal {
    pub val name: string;

    constructor(name: string) {
        this.name = name;
    }

    pub fn speak() {
        println("\${this.name} makes a sound");
    }

    pub fn introduce() {
        println("This is \${this.name}.");
    }
}

class Dog : Animal {
    val breed: string;

    constructor(name: string, breed: string) {
        // Run the parent constructor
        super(name);
        this.breed = breed;
    }

    // override says this replaces a parent method;
    // a misspelt name is then an error instead of a new method
    pub override fn speak() {
        println("\${this.name} the \${this.breed} barks: Woof!");
    }

    pub fn fetch() {
        println("\${this.name} fetches the ball!");
    }
}

class Cat : Animal {
    constructor(name: string) {
        super(name);
    }

    pub override fn speak() {
        // Call the parent's version, then add to it
        super.speak();
        println("...and that sound is: Meow!");
    }
}

fn main() {
    val dog = Dog("Max", "Golden Retriever");
    val cat = Cat("Luna");

    // introduce() is inherited from Animal
    dog.introduce();
    dog.speak();
    dog.fetch();

    cat.introduce();
    cat.speak();

    // A Dog or a Cat can be used wherever an Animal is expected
    val animals: Array<Animal> = [Animal("Generic"), dog, cat];
    println("\\nEveryone speaks:");
    for animal in animals {
        animal.speak();
    }
}`
    },
    {
        id: 31,
        title: "Structs",
        content: `
            <h3 class="text-lg font-semibold mb-2">Structs</h3>
            <p class="mb-4">Structs are lightweight data containers without methods.</p>
            <ul class="list-disc list-inside ml-2 mb-4 space-y-2">
                <li>Simple data grouping</li>
                <li>Initialized with <code>Name { field: value }</code></li>
                <li>Access fields with dot notation</li>
                <li>Use for simple data transfer objects</li>
            </ul>
        `,
        initialCode: `package main;

struct Point {
    x: int;
    y: int;
}

struct Color {
    r: int;
    g: int;
    b: int;
}

struct Pixel {
    position: Point;
    color: Color;
}

fn main() {
    // Create struct instances
    val origin = Point { x: 0, y: 0 };
    val red = Color { r: 255, g: 0, b: 0 };

    println("Origin: (\${origin.x}, \${origin.y})");
    println("Red: rgb(\${red.r}, \${red.g}, \${red.b})");

    // Nested structs
    val pixel = Pixel {
        position: Point { x: 100, y: 200 },
        color: Color { r: 0, g: 255, b: 0 }
    };

    println("Pixel at (\${pixel.position.x}, \${pixel.position.y})");
}`
    },
    {
        id: 32,
        title: "Enums",
        content: `
            <h3 class="text-lg font-semibold mb-2">Enumerations</h3>
            <p class="mb-4">Enums define a type with a fixed set of values.</p>
            <ul class="list-disc list-inside ml-2 mb-4 space-y-2">
                <li>Define named constants</li>
                <li>Variants can hold data: <code>Circle(radius: int)</code></li>
                <li>Pattern match with <code>when</code>, writing the full name: <code>Direction.NORTH -&gt; ...</code></li>
                <li>A <code>when</code> used as a value must cover every variant or have an <code>else</code>; leaving one out is an error</li>
                <li>An enum value prints as its name: <code>Direction.NORTH</code></li>
                <li>Type-safe alternatives to magic strings/numbers</li>
            </ul>
        `,
        initialCode: `package main;

enum Direction {
    NORTH,
    SOUTH,
    EAST,
    WEST
}

// Variants can hold data
enum Shape {
    Circle(radius: int),
    Rect(width: int, height: int),
    Empty
}

fn describeDirection(dir: Direction) string {
    return when (dir) {
        Direction.NORTH -> "Going up";
        Direction.SOUTH -> "Going down";
        Direction.EAST -> "Going right";
        Direction.WEST -> "Going left";
    };
}

fn area(shape: Shape) int {
    // The pattern binds the variant's data to names
    return when (shape) {
        Shape.Circle(r) -> 3 * r * r;
        Shape.Rect(w, h) -> w * h;
        Shape.Empty -> 0;
    };
}

fn main() {
    val heading = Direction.NORTH;

    // An enum value prints as its name
    println("Heading: $heading");
    println("Direction: \${describeDirection(heading)}");
    println("Is north: \${heading == Direction.NORTH}");
    println("Is south: \${heading == Direction.SOUTH}");

    println("Circle area: \${area(Shape.Circle(2))}");
    println("Rect area: \${area(Shape.Rect(4, 5))}");
    println("Empty area: \${area(Shape.Empty)}");
    println("A shape: \${Shape.Rect(4, 5)}");
}`
    },
    {
        id: 33,
        title: "Defer Statements",
        content: `
            <h3 class="text-lg font-semibold mb-2">Defer for Cleanup</h3>
            <p class="mb-4">The <code>defer</code> statement schedules code to run when the function returns.</p>
            <ul class="list-disc list-inside ml-2 mb-4 space-y-2">
                <li>Guaranteed cleanup (like Go's defer)</li>
                <li>Runs even if function returns early or throws</li>
                <li>Multiple defers execute in LIFO order (last-in, first-out)</li>
                <li>Perfect for resource cleanup</li>
            </ul>
        `,
        initialCode: `package main;

fn processData() {
    println("1. Starting process");

    defer println("5. Cleanup complete (defer 1)");
    defer println("4. Releasing resources (defer 2)");

    println("2. Doing work...");
    println("3. Work complete");

    // Defers run in reverse order when function ends
}

fn earlyReturn(value: int) {
    defer println("  Defer always runs!");

    if (value < 0) {
        println("  Early return for negative");
        return;
    }

    println("  Normal path");
}

fn main() {
    processData();

    println("\\nTesting early return:");
    earlyReturn(-1);
    earlyReturn(5);
}`
    },
    {
        id: 34,
        title: "Concurrency - Goroutines",
        content: `
            <h3 class="text-lg font-semibold mb-2">Lightweight Threads</h3>
            <p class="mb-4">Goroutines are lightweight threads for concurrent execution.</p>
            <ul class="list-disc list-inside ml-2 mb-4 space-y-2">
                <li>Launch with <code>go worker(id);</code> or <code>go fn() { ... };</code></li>
                <li><code>go</code> returns at once; the goroutine runs later</li>
                <li>Goroutines run side by side. Here each one waits a different time, so the output order is always the same</li>
                <li>Use <code>concurrent.sleep()</code> for delays</li>
            </ul>
        `,
        initialCode: `package main;

use concurrent;

// Each worker waits a different time, so they finish in a known order
fn worker(id: int) {
    concurrent.sleep(id * 100);
    println("Worker $id done");
}

fn main() {
    println("Launching workers...");

    // Launch goroutines with go
    for id in 1..=3 {
        go worker(id);
    }

    // An anonymous function works too
    go fn() {
        concurrent.sleep(400);
        println("Anonymous goroutine done");
    };

    // go does not wait: this line prints before any worker is done
    println("Workers launched!");

    // Give the goroutines time to finish
    // (the next steps show better ways to wait)
    concurrent.sleep(600);

    println("All workers finished");
}`
    },
    {
        id: 35,
        title: "Concurrency - Channels",
        content: `
            <h3 class="text-lg font-semibold mb-2">Channel Communication</h3>
            <p class="mb-4">Channels are typed conduits for safe goroutine communication.</p>
            <ul class="list-disc list-inside ml-2 mb-4 space-y-2">
                <li>Create with <code>Channel&lt;T&gt;(size)</code></li>
                <li>Send with <code>ch.send(value)</code></li>
                <li>Receive with <code>ch.receive()</code>, which waits for a value</li>
                <li>Close with <code>ch.close()</code>; receiving from a closed, empty channel gives <code>None</code>, so <code>ch.receive() ?: break</code> ends a loop</li>
                <li><code>select</code> waits for the first case that is ready; <code>time.after(ms)</code> is a channel that delivers after a delay, which makes a timeout</li>
            </ul>
        `,
        initialCode: `package main;

use concurrent;
use time;

fn producer(ch: Channel<int>, count: int) {
    for i in 1..=count {
        ch.send(i * 10);
    }
    // No more values are coming
    ch.close();
}

fn main() {
    val ch = Channel<int>(2);

    go producer(ch, 5);

    // receive() waits for a value; None means closed and empty
    loop {
        val value = ch.receive() ?: break;
        println("Received: $value");
    }
    println("Channel closed");

    // select waits for whichever case is ready first
    val quiet = Channel<string>(1);
    select {
        case msg <- quiet:
            println("Got: $msg");
        case t <- time.after(100):
            println("No message after 100 ms");
    }

    quiet.send("hello");
    select {
        case msg <- quiet:
            println("Got: $msg");
        case t <- time.after(100):
            println("No message after 100 ms");
    }

    println("\\nDone!");
}`
    },
    {
        id: 36,
        title: "Concurrency - WaitGroup",
        content: `
            <h3 class="text-lg font-semibold mb-2">Synchronization</h3>
            <p class="mb-4">WaitGroup waits for a collection of goroutines to finish.</p>
            <ul class="list-disc list-inside ml-2 mb-4 space-y-2">
                <li>Create with <code>WaitGroup()</code></li>
                <li><code>wg.add(n)</code> - Add to wait count</li>
                <li><code>wg.done()</code> - Decrement count (call when done)</li>
                <li><code>wg.wait()</code> - Block until count is zero</li>
                <li>Combine with <code>defer</code> for safety</li>
                <li><code>AtomicInt(0)</code> makes a number that goroutines can change safely: <code>.add(n)</code> to change it, <code>.load()</code> to read it</li>
            </ul>
        `,
        initialCode: `package main;

use concurrent;

fn task(id: int, wg: WaitGroup, total: AtomicInt) {
    defer wg.done();

    // Pretend to work, then add a result to the shared total
    concurrent.sleep(50);
    total.add(id * id);
}

fn main() {
    val wg = WaitGroup();
    val numTasks = 4;

    // An AtomicInt is a number that goroutines can change safely
    val total = AtomicInt(0);

    println("Starting $numTasks tasks and waiting for them...");

    for id in 1..=numTasks {
        wg.add(1);
        go task(id, wg, total);
    }
    wg.wait();

    println("All tasks complete!");
    println("Sum of squares 1..$numTasks: \${total.load()}");
}`
    },
    {
        id: 37,
        title: "Async/Await",
        content: `
            <h3 class="text-lg font-semibold mb-2">Asynchronous Programming</h3>
            <p class="mb-4">Write async code that looks synchronous with <code>async</code> and <code>await</code>.</p>
            <ul class="list-disc list-inside ml-2 mb-4 space-y-2">
                <li><code>async fn</code> declares an async function</li>
                <li><code>await</code> waits for an async call to finish; it can only be used inside an <code>async fn</code></li>
                <li><code>await async.delay(ms)</code> pauses for a number of milliseconds</li>
                <li>Calling an async function starts it and gives a <code>Future</code>; several can run at the same time</li>
                <li><code>async.all([...])</code> waits for all of them and gives the results in the order you listed them</li>
                <li><code>async.race([...])</code> gives the first to finish; <code>async.timeout(future, ms)</code> throws if it takes too long</li>
                <li><code>future.then((value) => ...)</code> transforms the result</li>
                <li>Calling an async function from <code>main</code> runs it to the end</li>
            </ul>
        `,
        initialCode: `package main;

use async;

async fn fetchData(id: int, ms: int) string {
    await async.delay(ms);
    return "Data-$id";
}

async fn processAll() {
    // One at a time: await waits for the result
    val data1 = await fetchData(1, 100);
    println("Got: $data1");

    // Calling an async function starts it and gives a Future
    val slow = fetchData(2, 200);
    val quick = fetchData(3, 100);

    // Both are already running; wait for both
    val both = await async.all([slow, quick]);
    println("Got together: $both");

    // race gives the first one to finish
    val winner = await async.race([fetchData(4, 300), fetchData(5, 50)]);
    println("Fastest: $winner");

    // timeout gives up on a slow one
    try {
        await async.timeout(fetchData(6, 400), 100);
    } catch (e) {
        println("Gave up: \${e.message}");
    }

    // then transforms the result of a Future
    val size = await fetchData(7, 10).then((data) => data.length());
    println("Length of Data-7: $size");
}

fn main() {
    println("=== Async/Await Demo ===");
    processAll();
    println("=== Done ===");
}`
    },
    {
        id: 38,
        title: "Challenge: FizzBuzz",
        content: `
            <h3 class="text-lg font-semibold mb-2">Challenge: FizzBuzz</h3>
            <p class="mb-4">Combine loops, conditionals, and pattern matching.</p>
            <p class="mb-4">Print numbers 1 to 20:</p>
            <ul class="list-disc list-inside ml-2 mb-4 space-y-2">
                <li>If divisible by 3, print "Fizz"</li>
                <li>If divisible by 5, print "Buzz"</li>
                <li>If divisible by both, print "FizzBuzz"</li>
                <li>Otherwise, print the number</li>
            </ul>
        `,
        initialCode: `package main;

fn main() {
    println("=== FizzBuzz ===");

    for i in 1..=20 {
        // when without a subject picks the first true condition
        val output = when {
            i % 15 == 0 -> "FizzBuzz";
            i % 3 == 0 -> "Fizz";
            i % 5 == 0 -> "Buzz";
            else -> "$i";
        };

        println(output);
    }
}`
    },
    {
        id: 39,
        title: "Challenge: Prime Numbers",
        content: `
            <h3 class="text-lg font-semibold mb-2">Challenge: Prime Numbers</h3>
            <p class="mb-4">Write a function to check if a number is prime.</p>
            <p class="mb-4">A prime number is greater than 1 and has no divisors other than 1 and itself.</p>
        `,
        initialCode: `package main;

fn isPrime(n: int) bool {
    if (n <= 1) {
        return false;
    }
    if (n == 2) {
        return true;
    }
    if (n % 2 == 0) {
        return false;
    }

    var i = 3;
    while (i * i <= n) {
        if (n % i == 0) {
            return false;
        }
        i += 2;
    }

    return true;
}

fn main() {
    println("Prime numbers from 1 to 30:");

    for i in 1..=30 {
        if (isPrime(i)) {
            println("$i is prime");
        }
    }
}`
    },
    {
        id: 40,
        title: "Challenge: Worker Pool",
        content: `
            <h3 class="text-lg font-semibold mb-2">Challenge: Worker Pool Pattern</h3>
            <p class="mb-4">Implement a concurrent worker pool that processes jobs.</p>
            <ul class="list-disc list-inside ml-2 mb-4 space-y-2">
                <li>Create a job channel and a result channel</li>
                <li>Launch multiple worker goroutines</li>
                <li>Send jobs, close the job channel so the workers stop, and collect results</li>
            </ul>
            <p class="mb-4">Which worker takes which job changes from run to run, and so does the order of the results. Sorting them gives the same output every time.</p>
        `,
        initialCode: `package main;

use concurrent;

fn worker(jobs: Channel<int>, results: Channel<int>, wg: WaitGroup) {
    defer wg.done();

    loop {
        // receive() waits for a job; None means the channel is closed and empty
        val job = jobs.receive() ?: break;

        concurrent.sleep(10);
        results.send(job * 2);
    }
}

fn main() {
    val numJobs = 6;
    val numWorkers = 3;

    val jobs = Channel<int>(numJobs);
    val results = Channel<int>(numJobs);
    val wg = WaitGroup();

    // Start the workers
    for id in 1..=numWorkers {
        wg.add(1);
        go worker(jobs, results, wg);
    }
    println("Started $numWorkers workers");

    // Send the jobs, then close the channel: no more are coming
    for j in 1..=numJobs {
        jobs.send(j);
    }
    jobs.close();
    println("Sent $numJobs jobs");

    // Wait for the workers to finish
    wg.wait();

    // Collect results: they arrive in any order, so sort them
    var doubled: Array<int> = [];
    var total = 0;
    for r in 0..numJobs {
        val result = results.receive();
        doubled.push(result);
        total += result;
    }

    println("Results: \${doubled.sort()}");
    println("Total: $total");
}`
    },
    {
        id: 41,
        title: "Best Practices",
        content: `
            <h3 class="text-lg font-semibold mb-2">Style Guidelines</h3>
            <p class="mb-4">Follow these best practices for clean Stratos code.</p>
            <ul class="list-disc list-inside ml-2 mb-4 space-y-2">
                <li><strong>Naming:</strong> <code>camelCase</code> for variables/functions, <code>PascalCase</code> for types</li>
                <li><strong>Immutability:</strong> Prefer <code>val</code>. Only use <code>var</code> when necessary</li>
                <li><strong>String Interpolation:</strong> Use <code>$var</code> instead of concatenation</li>
                <li><strong>Error Handling:</strong> Prefer Result/Optional over exceptions</li>
                <li><strong>Defer:</strong> Use for cleanup operations</li>
                <li><strong>Concurrency:</strong> Prefer channels over shared memory</li>
                <li><strong>Testing:</strong> Put tests in files ending in <code>_test.st</code> and run them with <code>stratos test</code> on your own machine (this tutorial only runs programs)</li>
            </ul>
        `,
        initialCode: `package main;

// Good: PascalCase for types
struct UserProfile {
    name: string;
    email: string;
}

// Good: Descriptive function name
fn createUserProfile(name: string, email: string) Result<UserProfile, string> {
    // Good: Validate input, return Result
    if (name == "") {
        return Err("Name is required");
    }

    return Ok(UserProfile { name: name, email: email });
}

fn register(name: string, email: string) {
    // Good: Use val for immutability
    val result = createUserProfile(name, email);

    // Good: Pattern match on Result
    when (result) {
        Ok(user) -> {
            // Good: Use string interpolation
            println("Created user: \${user.name} <\${user.email}>");
        }
        Err(error) -> {
            println("Failed: $error");
        }
    }
}

fn main() {
    register("Alice", "alice@example.com");
    register("", "nobody@example.com");
}`
    },
    {
        id: 42,
        title: "DevTools - Logging",
        content: `
            <h3 class="text-lg font-semibold mb-2">DevTools: Structured Logging</h3>
            <p class="mb-4">Stratos includes built-in DevTools for debugging and profiling. Run any program with <code>--devtools</code> and open <code>http://localhost:9222</code> in your browser.</p>
            <p class="mb-4">The <strong>Logging</strong> view shows real-time structured logs from your program:</p>
            <ul class="list-disc list-inside ml-2 mb-4 space-y-2">
                <li>Use <code>log.debug()</code>, <code>log.info()</code>, <code>log.warn()</code>, <code>log.error()</code></li>
                <li>Filter logs by severity level</li>
                <li>Search across all log messages</li>
                <li>Click any entry to see full details</li>
                <li>Export logs to a text file</li>
            </ul>
            <p class="mb-4">Log lines are written to the error stream, so here they appear in red below the normal output, with colour codes around the level.</p>
            <p class="mb-4">Try running this with: <code>stratos run --devtools program.st</code></p>
        `,
        initialCode: `package main;

use log;

fn processOrder(orderId: int, amount: int) {
    log.info("Processing order $orderId");
    log.debug("Amount: $amount");

    if amount < 0 {
        log.error("Invalid amount: negative value");
        return;
    }

    if amount > 10000 {
        log.warn("Large order amount detected");
    }

    log.info("Order $orderId processed");
}

fn main() {
    log.info("Application starting");

    processOrder(1001, 250);
    processOrder(1002, 15000);
    processOrder(1003, -50);

    log.info("Application completed");
}`
    },
    {
        id: 43,
        title: "DevTools - Memory Profiling",
        content: `
            <h3 class="text-lg font-semibold mb-2">DevTools: Memory View</h3>
            <p class="mb-4">The <strong>Memory</strong> tab in DevTools monitors memory usage and garbage collection.</p>
            <ul class="list-disc list-inside ml-2 mb-4 space-y-2">
                <li><strong>Stats dashboard:</strong> Current memory usage, object count, GC collections</li>
                <li><strong>GC history:</strong> Table of every garbage collection event with pause times</li>
                <li><strong>Visual bar:</strong> See memory usage at a glance</li>
                <li>Pause times are color-coded: green (&lt;5ms), yellow (&lt;20ms), red (&gt;20ms)</li>
            </ul>
            <p class="mb-4">Stratos uses a mark-and-sweep garbage collector that can detect and break circular references.</p>
        `,
        initialCode: `package main;

class Node {
    pub var value: int;
    pub var next: Optional<Node> = None;

    constructor(v: int) {
        this.value = v;
    }
}

fn main() {
    println("Memory profiling demo");

    // Create many objects to trigger GC
    var count = 0;
    var cycles = 0;
    while count < 200 {
        val node = Node(count);

        if count % 10 == 0 {
            // Two nodes that point at each other: a circular reference
            val node2 = Node(count + 1);
            node.next = Some(node2);
            node2.next = Some(node);
            cycles++;
        }

        count++;
    }

    println("Created $count nodes and $cycles circular references");
    println("Check Memory tab for GC stats");
}`
    },
    {
        id: 44,
        title: "DevTools - Debugger",
        content: `
            <h3 class="text-lg font-semibold mb-2">DevTools: Step Debugger</h3>
            <p class="mb-4">The <strong>Debugger</strong> tab provides a full step-through debugging experience, similar to VS Code.</p>
            <ul class="list-disc list-inside ml-2 mb-4 space-y-2">
                <li><strong>Breakpoints:</strong> Click the gutter (left of line numbers) to set breakpoints</li>
                <li><strong>Step Over (F10):</strong> Execute the current line, skip into function calls</li>
                <li><strong>Step Into (F11):</strong> Step into function calls</li>
                <li><strong>Step Out (Shift+F11):</strong> Run until the current function returns</li>
                <li><strong>Resume (F5):</strong> Continue running until the next breakpoint</li>
                <li><strong>Call Stack:</strong> See the full chain of function calls</li>
                <li><strong>Variables:</strong> Inspect all local and global variables at any pause point</li>
                <li><strong>Watch:</strong> Add custom expressions to evaluate at each step</li>
            </ul>
        `,
        initialCode: `package main;

fn fibonacci(n: int) int {
    if n <= 1 {
        return n;
    }
    return fibonacci(n - 1) + fibonacci(n - 2);
}

fn factorial(n: int) int {
    var result = 1;
    var i = 2;
    while i <= n {
        result *= i;
        i++;
    }
    return result;
}

fn main() {
    println("Debugger demo - set breakpoints!");

    // Try breakpointing here and stepping through
    for i in 1..=5 {
        val fib = fibonacci(i);
        val fact = factorial(i);
        println("fib($i) = $fib, $i! = $fact");
    }
}`
    },
    {
        id: 45,
        title: "DevTools - Network Monitor",
        content: `
            <h3 class="text-lg font-semibold mb-2">DevTools: Network View</h3>
            <p class="mb-4">The <strong>Network</strong> tab monitors HTTP requests made by your Stratos program.</p>
            <ul class="list-disc list-inside ml-2 mb-4 space-y-2">
                <li><strong>Request table:</strong> See every HTTP request with method, URL, status, size, and duration</li>
                <li><strong>Filtering:</strong> Filter by HTTP method or search by URL</li>
                <li><strong>Detail panel:</strong> Click a request to see headers, response body, and timing</li>
                <li><strong>Timing waterfall:</strong> Visual breakdown of DNS, connect, send, wait, and receive times</li>
                <li>Status codes are color-coded: green (2xx), yellow (3xx), red (4xx/5xx)</li>
            </ul>
            <p class="mb-4">Programs run in this tutorial have no network access, so the example below only simulates a server answering requests. The <code>json</code> module reads the responses: <code>json.jsonParse(text)</code>, then <code>.get("field")</code> with <code>.asString()</code>, <code>.asInt()</code> or <code>.asArray()</code>.</p>
        `,
        initialCode: `package main;

use json;

// A stand-in for a server: it answers requests without using the network
fn handle(method: string, path: string) string {
    return when (path) {
        "/api/status" -> "{\\"status\\": \\"ok\\", \\"uptime\\": 42}";
        "/api/users" -> "{\\"users\\": [\\"Alice\\", \\"Bob\\"]}";
        else -> "{\\"error\\": \\"Not Found\\"}";
    };
}

fn main() {
    println("Network demo - simulated requests");

    // Read fields out of a JSON response
    val status = json.jsonParse(handle("GET", "/api/status"));
    println("GET /api/status");
    println("  status: \${status.get("status")?.asString() ?: "unknown"}");
    println("  uptime: \${status.get("uptime")?.asInt() ?: 0}");

    val users = json.jsonParse(handle("GET", "/api/users"));
    println("GET /api/users");
    for user in users.get("users").unwrap().asArray() {
        println("  user: \${user.asString()}");
    }

    val missing = json.jsonParse(handle("GET", "/api/missing"));
    println("GET /api/missing");
    println("  error: \${missing.get("error")?.asString() ?: "none"}");
}`
    },
    {
        id: 46,
        title: "DevTools - Performance Profiling",
        content: `
            <h3 class="text-lg font-semibold mb-2">DevTools: Performance View</h3>
            <p class="mb-4">The <strong>Performance</strong> tab records CPU profiles to find bottlenecks in your code.</p>
            <ul class="list-disc list-inside ml-2 mb-4 space-y-2">
                <li><strong>Recording:</strong> Click Record, run your code, then click Stop</li>
                <li><strong>Flame Graph:</strong> Visual stack trace showing where time is spent</li>
                <li><strong>Functions Table:</strong> Self time vs total time per function, sortable by any column</li>
                <li><strong>Call Tree:</strong> Hierarchical view of function call relationships</li>
            </ul>
            <p class="mb-4">The profiler hooks into every function call. Self time is time spent in the function itself; total time includes time in called functions.</p>
        `,
        initialCode: `package main;

fn bubbleSort(size: int) {
    var i = 0;
    while i < size {
        var j = 0;
        while j < size - i - 1 {
            j++;
        }
        i++;
    }
}

fn computeFib(n: int) int {
    if n <= 1 { return n; }
    return computeFib(n - 1) + computeFib(n - 2);
}

fn heavyWork() {
    bubbleSort(100);
    val fib = computeFib(20);
    println("fib(20) = $fib");
}

fn main() {
    println("Record a profile in the Performance tab");

    for round in 1..=3 {
        println("--- Round $round ---");
        heavyWork();
    }

    println("Check the flame graph!");
}`
    },
    {
        id: 47,
        title: "Congratulations!",
        content: `
            <h3 class="text-lg font-semibold mb-2">You're Ready!</h3>
            <p class="mb-4">You've completed the Stratos tutorial! You now know:</p>
            <ul class="list-disc list-inside ml-2 mb-4 space-y-2">
                <li>Variables, types, and string interpolation</li>
                <li>Control flow with if, while, for, and when</li>
                <li>Functions, lambdas, and the pipe operator</li>
                <li>Collections: Arrays, Maps, destructuring</li>
                <li>Error handling with Result, Optional, and try-catch</li>
                <li>OOP: Classes, interfaces, inheritance, structs, enums</li>
                <li>Concurrency: Goroutines, channels, WaitGroups</li>
                <li>Async/await for asynchronous programming</li>
                <li>Standard library modules</li>
                <li>DevTools: Logging, Memory, Debugger, Network, and Performance profiling</li>
            </ul>
            <p class="mb-4">Continue learning by building your own projects!</p>
        `,
        initialCode: `package main;

fn main() {
    println("Congratulations on completing the Stratos tutorial!");

    val skills = [
        "Variables & Types",
        "Control Flow",
        "Functions & Lambdas",
        "Collections",
        "Error Handling",
        "OOP & Structs",
        "Concurrency",
        "Async/Await",
        "DevTools & Profiling"
    ];

    println("\\nYou've learned:");
    for skill in skills {
        println("  - $skill");
    }

    println("\\nYou're ready to build amazing things with Stratos!");
}`
    }
];
