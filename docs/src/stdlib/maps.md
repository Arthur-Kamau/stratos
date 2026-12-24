---
title: Maps
description: Key-value maps in Stratos
---

# Maps

A map stores values by key. Maps are built into the language: there is nothing to import.

::: warning There is no `maps` module
Earlier versions of this page described an immutable `maps` module (`use maps;`, `maps.create()`). That module does not exist in the standard library: `use maps;` fails with `Could not find module 'maps'`. Use map literals and the methods below.
:::

## Creating Maps

Write a map as a literal. Keys are strings (or bare identifiers); the declared type gives the value type:

```stratos
package main;

fn main() {
    val ages: map<string, int> = {"alice": 30, "bob": 25};
    println(ages);  // {"alice": 30, "bob": 25}

    var empty: map<string, int> = {};
    println(empty.size());  // 0
}
```

## Adding and Updating Values

Assign through an index, or call `put`. Both change the map in place:

```stratos
package main;

fn main() {
    var config: map<string, string> = {"host": "localhost"};

    config["port"] = "8080";
    config.put("debug", "true");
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

    val host = config.get("host");
    println("Host: $host");  // Host: localhost

    // Index syntax also works
    val port = config["port"];
    println("Port: $port");  // Port: 8080
}
```

### Checking for a Key

```stratos
package main;

fn main() {
    val config: map<string, string> = {"host": "localhost"};

    println(config.containsKey("host"));     // true
    println(config.containsKey("timeout"));  // false
}
```

::: warning Missing keys
Reading a key that is not in the map (`config["timeout"]` or `config.get("timeout")`) does not raise an error and does not return `None`: it returns an empty value that cannot be printed or compared. Check with `containsKey` first.
:::

## Map Information

```stratos
package main;

fn main() {
    val scores: map<string, int> = {"math": 90, "art": 85};

    println(scores.size());    // 2
    println(scores.length());  // 2
}
```

## Iteration

`keys()` returns an array you can loop over. The order of the entries is not defined:

```stratos
package main;

fn main() {
    val scores: map<string, int> = {"math": 90, "art": 85};

    for key in scores.keys() {
        println("${key}: ${scores[key]}");
    }

    var total = 0;
    for key in scores.keys() {
        total += scores[key];
    }
    println("Total: " + total);  // Total: 175
}
```

## Complete Example

```stratos
package main;

fn main() {
    var inventory: map<string, int> = {"apples": 5, "pears": 2};

    // Restock
    inventory["apples"] = inventory["apples"] + 10;
    inventory["plums"] = 7;

    if (inventory.containsKey("pears")) {
        println("Pears in stock: " + inventory["pears"]);  // Pears in stock: 2
    }

    var total = 0;
    for fruit in inventory.keys() {
        total += inventory[fruit];
    }

    println("Kinds of fruit: " + inventory.size());  // Kinds of fruit: 3
    println("Total items: " + total);                // Total items: 24
}
```

## API Reference

| Operation | Syntax | Notes |
|-----------|--------|-------|
| Create | `{"key": value}` | Annotate the type: `map<string, int>` |
| Read | `m["key"]`, `m.get("key")` | See the warning on missing keys |
| Write | `m["key"] = value`, `m.put("key", value)` | Changes the map in place |
| Has key | `m.containsKey("key")` | Returns `bool` |
| Size | `m.size()`, `m.length()` | Number of entries |
| Keys | `m.keys()` | `Array` of keys |
| Values | `m.values()` | `Array` of values (can be printed; see below) |

::: warning Not working yet
These map methods are registered but fail on every map with `Type error calling maps.<name>(): argument types do not match what the function accepts`: `has`, `set`, `remove`, `isEmpty`, `merge`, `containsValue`, `first`, `last`. `clear()` runs but leaves the map unchanged. A map cannot be iterated directly (`for k in m` fails with `Unsupported map type in for loop`); iterate over `m.keys()`. The array returned by `values()` can be printed but not looped over when the values are numbers (`Failed to iterate over any array in for loop`). Map literals do not accept integer keys. There is no way to remove a key at present.
:::

## See Also

- [Collections](/stdlib/collections) - Lists, sets and other containers
- [Basics](/guide/basics) - Arrays and maps in the language guide
