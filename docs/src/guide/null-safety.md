---
title: None Safety
description: Optional types and safe value handling in Stratos
---

# None Safety

Stratos provides robust None safety features to prevent null pointer exceptions and make code more reliable. Learn how to work with optional values safely.

## The Problem with None

Traditional languages allow any reference to be empty, which leads to runtime errors:

```stratos
// In languages without None safety:
val user = getUser(123);
println(user.name);  // ❌ Crashes if there is no user!
```

Stratos solves this with **Optional types** that make absence explicit in the type system.

## Optional Types

### Declaration Syntax

In Stratos, `Optional<Type>` is used to indicate that a value can be None. `Type?` is a shorter spelling of the same type.

```stratos
// Always holds a value
val name: string = "Alice";

// May hold a value
val maybeName: Optional<string> = None;         // ✅ Allowed
val userName: Optional<string> = Some("Bob");   // ✅ Also allowed
val nickname: string? = Some("Bobby");          // `string?` is the same as Optional<string>
```

## Creating Optional Values

### Using Optional\<T>

```stratos
// Explicit Optional type with Some wrapper
val maybeNumber: Optional<int> = Some(42);
val empty: Optional<int> = None;

// Check if value exists
when (maybeNumber) {
    Some(v) -> {
        println("Value is " + v);
    }
    None -> {
        println("No value");
    }
}
// Output: Value is 42
```

::: info
**Important**: When assigning a value to an Optional type, you must wrap it with `Some()`. When assigning None, use `None` directly.
:::

### Checking Optional Values

```stratos
val number: Optional<int> = Some(42);
val noNumber: Optional<int> = None;

// isSome() is true when a value is present, isNone() when it is absent
if number.isSome() {
    println("Has a value");             // Has a value
}

if noNumber.isNone() {
    println("No value present");        // No value present
}

// Optionals can be compared and printed
println(noNumber == None);              // true
println(number == Some(42));            // true
println(number);                        // Some(42)
println(noNumber);                      // None
```

## Getting the Value Out

### `unwrap()` and `unwrapOr()`

`unwrap()` returns the value and raises a runtime error if there is none. `unwrapOr(default)` returns the default instead.

```stratos
val maybeAge: Optional<int> = Some(25);
val missing: Optional<int> = None;

if maybeAge.isSome() {
    val age: int = maybeAge.unwrap();
    println("Age: " + age);             // Age: 25
}

println(maybeAge.unwrapOr(0));          // 25
println(missing.unwrapOr(0));           // 0
```

### Pattern Matching with `when`

In pattern matching, the variable in `Some(v)` is the unwrapped value:

```stratos
val maybeScore: Optional<int> = Some(95);

when (maybeScore) {
    Some(score) -> {
        // 'score' is an int here
        println("Score: " + score);
        println("Grade: " + (if (score >= 90) "A" else "B"));
    }
    None -> {
        println("No score available");
    }
}
```

## Safe Access Operators

### Safe Navigation (`?.`)

`a?.b` reads a field or calls a method on an optional value. If `a` is `None`, the whole expression is `None` and nothing is called. Calls can be chained:

```stratos
class User {
    pub var name: string;
    pub var email: Optional<string>;

    constructor(name: string, email: Optional<string>) {
        this.name = name;
        this.email = email;
    }

    pub fn initial() string {
        return this.name.substring(0, 1);
    }
}

fn lookup(id: int) Optional<User> {
    if id == 1 {
        return Some(User("Alice", Some("alice@example.com")));
    }
    if id == 2 {
        return Some(User("Bob", None));
    }
    return None;
}

fn main() {
    println(lookup(1)?.name);              // Alice
    println(lookup(9)?.name);              // None

    // Method call through an optional
    println(lookup(1)?.initial());         // A

    // Chain through a field that is itself optional
    println(lookup(1)?.email?.length());   // 17
    println(lookup(2)?.email?.length());   // None
    println(lookup(9)?.email?.length());   // None
}
```

### Default Values (`?:`)

The elvis operator `a ?: b` gives the value inside `a`, or `b` when `a` is `None`. The right side is only evaluated when it is needed:

```stratos
val name: Optional<string> = None;

// If name is None, use "Guest"
val displayName = name ?: "Guest";
println(displayName);  // Guest

// With a value present
val actualName: Optional<string> = Some("Alice");
val display = actualName ?: "Guest";
println(display);  // Alice

// unwrapOr does the same as a method call
println(name.unwrapOr("Guest"));  // Guest
```

The right side may also leave the current function or loop: `return`, `throw`, `break` and `continue` are all allowed there. This gives an early exit without nesting:

```stratos
package main;

fn firstOrMinusOne(numbers: Array<int>) int {
    val first = numbers.first() ?: return -1;   // first() gives None for an empty array
    return first;
}

fn parsePort(text: string) int {
    return (text as? int) ?: throw Error("not a number: " + text);
}

fn main() {
    println(firstOrMinusOne([]));        // -1
    println(firstOrMinusOne([7, 8]));    // 7
    println(parsePort("8080"));          // 8080

    var total = 0;
    for val text in ["1", "x", "3"] {
        val n = (text as? int) ?: continue;   // skip what is not a number
        total += n;
    }
    println(total);                      // 4
}
```

::: info
There is no `??` operator: write `?:`. An `isSome()` check does not change the type of the variable, so use `?.`, `?:`, `when` or `unwrap()` to get at the value.
:::

### Combined Usage

`?.` and `?:` together replace most explicit checks:

```stratos
class Profile {
    pub var bio: Optional<string>;

    constructor(bio: Optional<string>) {
        this.bio = bio;
    }
}

class User {
    pub var profile: Optional<Profile>;

    constructor(profile: Optional<Profile>) {
        this.profile = profile;
    }
}

fn main() {
    val user = User(Some(Profile(Some("Software Developer"))));

    // Chain safe navigation with a default
    val bio = user.profile?.bio ?: "No bio available";
    println(bio);  // Software Developer

    val userWithoutProfile = User(None);
    val noBio = userWithoutProfile.profile?.bio ?: "No bio available";
    println(noBio);  // No bio available
}
```

## Checked Access

The compiler does not let you use a member of an optional value that might be `None`:

```
[Error] main.st:28:17: 'user' may be None (its type is 'User?'): use 'user?.name', or check it first (if user != None { ... }).
```

After a check, the value can be used directly. The compiler follows `if x != None`, `x.isSome()`, an early `return` on `None`, `&&` / `||` conditions and `while x != None`:

```stratos
package main;

class User {
    pub var name: string;

    constructor(name: string) {
        this.name = name;
    }
}

fn find(id: int) User? {
    if id == 1 {
        return Some(User("ada"));
    }
    return None;
}

fn describe(id: int) string {
    val user = find(id);
    if user == None {
        return "nobody";       // leaving here means user is present below
    }
    return user.name;
}

fn main() {
    val user = find(1);

    // println(user.name);     // Compile error: 'user' may be None

    if user != None {
        println(user.name);                      // ada
    }
    if user.isSome() {
        println(user.name);                      // ada
    }
    if user != None && user.name == "ada" {
        println("found ada");                    // found ada
    }

    println(describe(1));                        // ada
    println(describe(2));                        // nobody

    // ?. and the Optional methods never need a check
    println(find(2)?.name ?: "anonymous");       // anonymous
}
```

Checked access works for every type, not only class instances. Inside the check the name stands for the value itself, so printing it shows the value rather than `Some(...)`:

```stratos
package main;

fn length(text: string?) int {
    if text != None {
        println(text);          // abc (not Some("abc"))
        return text.length();
    }
    return 0;
}

fn next(n: int?) int {
    if n == None {
        return 0;
    }
    return n + 1;
}

fn main() {
    println(length(Some("abc")));   // 3
    println(length(None));          // 0
    println(next(Some(4)));         // 5
}
```

Assigning `None` to something that is not optional is also a compile error: `None cannot be assigned to 's': its type is 'string'. Declare it as 'string?' to allow None.`

## Pattern Matching with Optionals

### Basic Pattern Matching

```stratos
fn processOptional(value: Optional<int>) {
    when (value) {
        Some(v) -> {
            // v is the unwrapped int
            println("Got value: " + v);
            println("Doubled: " + (v * 2));
        }
        None -> {
            println("No value present");
        }
    }
}

fn main() {
    processOptional(Some(42));
    // Output:
    // Got value: 42
    // Doubled: 84

    processOptional(None);
    // Output: No value present
}
```

### Pattern Matching with Conditions

```stratos
fn categorizeOptional(value: Optional<int>) string {
    return when (value) {
        Some(v) if v > 100 -> "Large value";
        Some(v) if v > 0 -> "Positive value";
        Some(0) -> "Zero";
        Some(v) -> "Negative value";
        None -> "No value";
    };
}

fn main() {
    println(categorizeOptional(Some(150)));   // "Large value"
    println(categorizeOptional(Some(50)));    // "Positive value"
    println(categorizeOptional(Some(0)));     // "Zero"
    println(categorizeOptional(Some(-10)));   // "Negative value"
    println(categorizeOptional(None));        // "No value"
}
```

::: tip
**Pattern matching with guards**: You can add conditions to patterns using `if`. The bound variable is the unwrapped value in the guard condition and in the branch body.
:::

## Working with Functions

### Optional Parameters

```stratos
fn greet(name: string, title: Optional<string>) {
    val fullName = when (title) {
        Some(t) -> t + " " + name;
        None -> name;
    };

    println("Hello, " + fullName + "!");
}

fn main() {
    greet("Alice", Some("Dr."));  // Hello, Dr. Alice!
    greet("Bob", None);           // Hello, Bob!
}
```

### Optional Return Values

Functions can return Optional values by wrapping the result in `Some()` or returning `None`:

```stratos
class User {
    pub var name: string;

    constructor(name: string) {
        this.name = name;
    }
}

fn findUser(id: int) Optional<User> {
    if id <= 0 {
        return None;
    }

    // Simulate database lookup
    // Must wrap return value in Some()
    return Some(User("User" + id));
}

fn main() {
    val user1 = findUser(123);
    if user1.isSome() {
        println("Found: " + user1.unwrap().name);  // Found: User123
    } else {
        println("User not found");
    }

    val user2 = findUser(-1);
    // Safe navigation with a default
    val userName = user2?.name ?: "Anonymous";
    println(userName);  // Anonymous
}
```

::: info
**Return value wrapping**: When returning from a function with `Optional<T>` return type, you must use `Some(value)` to wrap non-None values, or return `None` directly.
:::

## Optional Collections

### Arrays with Optional Elements

```stratos
val numbers: Array<Optional<int>> = [Some(1), None, Some(3), None, Some(5)];

for num in numbers {
    val value = num ?: 0;
    println(value);
}
// Output: 1, 0, 3, 0, 5 (one per line)
```

### Filtering Optionals

```stratos
fn firstPositive(numbers: Array<int>) Optional<int> {
    for num in numbers {
        if num > 0 {
            return Some(num);
        }
    }
    return None;
}

fn main() {
    val nums1 = [-1, -2, 3, 4, 5];
    val result1 = firstPositive(nums1);
    println(result1 ?: -999);  // 3

    val nums2 = [-1, -2, -3];
    val result2 = firstPositive(nums2);
    println(result2 ?: -999);  // -999
}
```

## Complete Example: User Management

```stratos
package main;

class Address {
    pub var street: string;
    pub var city: string;
    pub var zipCode: Optional<string>;

    constructor(street: string, city: string, zipCode: Optional<string>) {
        this.street = street;
        this.city = city;
        this.zipCode = zipCode;
    }

    pub fn getFullAddress() string {
        val zip = this.zipCode ?: "No ZIP";
        return this.street + ", " + this.city + " " + zip;
    }
}

class User {
    pub var name: string;
    pub var email: Optional<string>;
    pub var address: Optional<Address>;
    pub var age: Optional<int>;

    constructor(name: string) {
        this.name = name;
        this.email = None;
        this.address = None;
        this.age = None;
    }

    pub fn getContactInfo() string {
        val emailInfo = this.email ?: "No email";
        val addressInfo = when (this.address) {
            Some(addr) -> addr.getFullAddress();
            None -> "No address";
        };

        return "Name: " + this.name + "\n" +
               "Email: " + emailInfo + "\n" +
               "Address: " + addressInfo;
    }

    pub fn isAdult() bool {
        // If age is None, assume not adult
        return (this.age ?: 0) >= 18;
    }
}

fn findUserById(id: int) Optional<User> {
    // Simulate database lookup
    when (id) {
        1 -> {
            val user = User("Alice");
            user.email = Some("alice@example.com");
            user.age = Some(25);
            return Some(user);
        }
        2 -> {
            val user = User("Bob");
            user.address = Some(Address("123 Main St", "New York", Some("10001")));
            user.age = Some(17);
            return Some(user);
        }
        else -> return None;
    }
}

fn main() {
    // User with all info
    val user1 = findUserById(1);
    when (user1) {
        Some(u) -> {
            // u is the unwrapped User here
            println(u.getContactInfo());
            println("Is adult: " + u.isAdult());
        }
        None -> println("User not found");
    }

    println("\n---");

    // User with partial info
    val user2 = findUserById(2);
    if user2.isSome() {
        val u = user2.unwrap();
        println(u.getContactInfo());
        println("Is adult: " + u.isAdult());
    }

    println("\n---");

    // User not found - safe navigation with a default
    val user3 = findUserById(999);
    val userName = user3?.name ?: "Unknown User";
    println("Looking for: " + userName);
}
```

## Best Practices

::: tip
**Make absence explicit**: Use `Optional<T>` to clearly indicate when values can be None. This makes your intent clear to the reader.
:::

::: tip
**Prefer safe operators**: `?.` and `?:` are shorter than explicit checks and cannot fail at run time.
:::

::: tip
**Use pattern matching**: `when` expressions with `Some`/`None` patterns handle both cases in one place and give you the unwrapped value.
:::

::: tip
**Prefer `unwrapOr` to `unwrap`**: `unwrap()` raises a runtime error on an empty Optional. Use it only after an `isSome()` check.
:::

::: info
**Default to plain types**: Only make types optional when absence is a valid state. Overusing optionals can make code harder to work with.
:::

::: info
**Always wrap with Some()**: Remember to wrap values with `Some()` when assigning to Optional types or returning from functions with Optional return types.
:::

## None Safety Quick Reference

| Feature | Syntax | Purpose |
|---------|--------|---------|
| Optional type | `Optional<Type>` or `Type?` | Declare a variable that may be empty |
| Some | `Some(42)` | Wrap value in Optional |
| None | `None` | Empty Optional |
| Check for value | `value.isSome()` | True if the Optional has a value |
| Check for None | `value.isNone()`, `value == None` | True if the Optional is empty |
| Get the value | `value.unwrap()` | The value; runtime error if empty |
| Default value | `value.unwrapOr(default)` | The value, or the default if empty |
| Pattern matching | `when (opt) { Some(v) -> ...; None -> ...; }` | Match on Optional, `v` is the unwrapped value |
| Safe navigation | `obj?.member`, `obj?.method()` | Member of the value, or `None` if `obj` is `None` |
| Default operator | `value ?: default` | The value, or the default if empty |
| Safe cast | `x as? Type` | `Some(value)`, or `None` if the cast fails |
| Early exit | `a ?: return x` | Also `throw`, `break`, `continue` |
| Checked access | `if x != None { ... }` | Inside, `x` is the value itself |
| Expect | `val v = expect f() else { return; };` | Unwrap or leave |

## Summary

Stratos's None safety system makes absent values visible in the types. Key features include:

- **Explicit Optional types** that make absence part of the type system
- **Safe navigation** (`?.`) that carries `None` through a chain of accesses
- **The elvis operator** (`?:`) for default values
- **Pattern matching** with the unwrapped value bound in `Some` branches
- **`unwrap()` and `unwrapOr()`** for getting the value out
- **`isSome()` / `isNone()`** for a quick presence check
