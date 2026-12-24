---
title: Maps
description: Key-value maps in Stratos
---

# Maps

A map stores values by key. Maps are built into the language: there is nothing to import.

::: info There is no `maps` module
Maps are a language feature, not a module. `use maps;` fails with `Could not find module 'maps'`. Use map literals and the methods below.
:::

## Creating Maps

Write a map as a literal. The declared type gives the key and value types. Keys can be strings or integers:

```stratos
package main;

fn main() {
    val ages: map<string, int> = {"bob": 25, "alice": 30};
    println(ages);  // {"alice": 30, "bob": 25}

    var empty: map<string, int> = {};
    println(empty.isEmpty());  // true

    val names: map<int, string> = {1: "one", 2: "two"};
    println(names[2]);  // two
}
```

A map prints with its keys in sorted order, whatever order they were written or added in.

## Adding and Updating Values

Assign through an index, or call `set` (or its synonym `put`):

```stratos
package main;

fn main() {
    var config: map<string, string> = {"host": "localhost"};

    config["port"] = "8080";
    config.set("debug", "true");
    config["host"] = "example.com";  // replaces the old value

    println(config["host"]);  // example.com
    println(config.size());   // 3
}
```

## Accessing Values

```stratos
package main;

fn main() {
    val config: map<string, string> = {"host": "localhost", "port": "8080"};

    // Index syntax: the key must exist
    val port = config["port"];
    println("Port: $port");  // Port: 8080

    // get() is safe: it gives None for a missing key
    println(config.get("host"));     // localhost
    println(config.get("timeout"));  // None

    // has() tests for a key
    println(config.has("host"));     // true
    println(config.has("timeout"));  // false
}
```

::: warning Missing keys
`config["timeout"]` on a key that is not in the map is a runtime error: `Key not found in map: "timeout"`. It can be caught with `try`/`catch`. Check with `has` when the key may be absent.
:::

## Removing Values

```stratos
package main;

fn main() {
    var stock: map<string, int> = {"apples": 5, "pears": 2, "plums": 7};

    stock.remove("pears");
    println(stock);            // {"apples": 5, "plums": 7}

    stock.clear();
    println(stock.isEmpty());  // true
}
```

## Map Information

```stratos
package main;

fn main() {
    val scores: map<string, int> = {"math": 90, "art": 85};

    println(scores.size());             // 2
    println(scores.length());           // 2
    println(scores.isEmpty());          // false
    println(scores.containsValue(85));  // true
}
```

## Iteration

A `for` loop over a map visits its keys in sorted order. `keys()` and `values()` return arrays in that same order:

```stratos
package main;

fn main() {
    val scores: map<string, int> = {"math": 90, "art": 85, "music": 70};

    for subject in scores {
        println("${subject}: ${scores[subject]}");
    }

    println(scores.keys());    // ["art", "math", "music"]
    println(scores.values());  // [85, 90, 70]

    var total = 0;
    for value in scores.values() {
        total += value;
    }
    println("Total: " + total);  // Total: 245
}
```

Output of the loop:
```
art: 85
math: 90
music: 70
```

::: tip Iteration order
The order is always by key (alphabetical for strings), not the order in which entries were inserted. If you need insertion order, keep the keys in an array alongside the map.
:::

## Merging

`merge` copies every entry of another map into this one, replacing values for keys that already exist:

```stratos
package main;

fn main() {
    var defaults: map<string, int> = {"retries": 3, "timeout": 30};

    defaults.merge({"timeout": 60, "verbose": 1});
    println(defaults);  // {"retries": 3, "timeout": 60, "verbose": 1}
}
```

## Maps Are Values

Assigning a map to another variable, or passing it to a function, copies it. Changes to the copy do not affect the original:

```stratos
package main;

fn addDefaults(settings: map<string, int>) map<string, int> {
    settings["volume"] = 5;  // changes the function's own copy
    return settings;
}

fn main() {
    val original: map<string, int> = {"brightness": 7};

    var copy = original;
    copy["contrast"] = 3;
    println(original);  // {"brightness": 7}
    println(copy);      // {"brightness": 7, "contrast": 3}

    val updated = addDefaults(original);
    println(original);  // {"brightness": 7}
    println(updated);   // {"brightness": 7, "volume": 5}

    // Two maps with the same entries are equal
    println(original == {"brightness": 7});  // true
}
```

To let a function change a map for its caller, return the changed map as `addDefaults` does. The same rule applies to arrays.

## Complete Example

```stratos
package main;

fn main() {
    var inventory: map<string, int> = {"apples": 5, "pears": 2};

    // Restock
    inventory["apples"] = inventory["apples"] + 10;
    inventory.set("plums", 7);

    if (inventory.has("pears")) {
        println("Pears in stock: " + inventory["pears"]);  // Pears in stock: 2
    }

    var total = 0;
    for fruit in inventory {
        println("${fruit}: ${inventory[fruit]}");
        total += inventory[fruit];
    }

    println("Kinds of fruit: " + inventory.size());  // Kinds of fruit: 3
    println("Total items: " + total);                // Total items: 24
}
```

## API Reference

| Operation | Syntax | Notes |
|-----------|--------|-------|
| Create | `{"key": value}`, `{1: value}` | Annotate the type: `map<string, int>` |
| Read | `m["key"]` | Runtime error if the key is missing |
| Safe read | `m.get("key")` | `None` if the key is missing |
| Write | `m["key"] = value`, `m.set("key", value)`, `m.put("key", value)` | Adds or replaces |
| Has key | `m.has("key")`, `m.containsKey("key")` | Returns `bool` |
| Has value | `m.containsValue(value)` | Returns `bool` |
| Remove | `m.remove("key")` | |
| Clear | `m.clear()` | Removes every entry |
| Size | `m.size()`, `m.length()` | Number of entries |
| Empty | `m.isEmpty()` | Returns `bool` |
| Keys | `m.keys()` | `Array` of keys, sorted |
| Values | `m.values()` | `Array` of values, in key order |
| Iterate | `for key in m { ... }` | Keys in sorted order |
| Merge | `m.merge(other)` | Copies `other`'s entries into `m` |
| Compare | `a == b` | True when both hold the same entries |

::: warning Limits
The `None` that `get` returns for a missing key prints as `None` but does not yet behave like one: `m.get("k") ?: fallback` and `m.get("k") == None` do not work, so test with `has`. A map with integer keys prints its keys quoted (`{"1": "one"}`). `first()` and `last()` are not usable (`Type error calling maps.first()`), and `entries()` returns its pairs in no particular order: iterate with `for key in m` instead.
:::

## See Also

- [Collections](/stdlib/collections) - Lists, sets and other containers
- [Basics](/guide/basics) - Arrays and maps in the language guide
