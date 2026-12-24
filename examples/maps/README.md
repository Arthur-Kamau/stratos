# Map (Dictionary) Operations Example

This example shows how maps (key-value collections) work in Stratos.

- `src/main.st` creates maps with the literal syntax and then calls `utilsDemo()`.
- `src/utils_demo.st` goes through the map methods.

## Running the Example

```bash
# From the project root
stratos run examples/maps

# Or from the maps directory
cd examples/maps
stratos run .
```

## What It Shows

| Section | Operations |
|---------|------------|
| 1 | `set`, index assignment, `get` (an Optional), `?:` for a default, `has`, `first`, `last` |
| 2 | `merge`, and that a map assigned to another variable is a copy |
| 3 | `entries` (pairs with `.first` and `.second`), `keys`, `values` |
| 4 | `containsValue` |
| 5 | `remove`, `clear`, `size`, `isEmpty` |
| 6 | Counting words with `map<string, int>` |
| 7 | Saving a map to a file and reading it back; comparing maps with `==` |

## The API in Short

```stratos
var config: map<string, string> = {"host": "localhost"};

config["port"] = "8080";          // add or replace
config.set("debug", "true");      // the same, as a method

println(config["host"]);          // localhost (a missing key is a runtime error)
println(config.get("timeout"));   // None
println(config.get("timeout") ?: "30");

if config.has("port") {
    config.remove("port");
}

for key in config {               // keys in sorted order
    println(key + " = " + config[key]);
}
```

Things to know:

- Maps are values. Assigning a map to another variable or passing it to a function
  copies it; `set`, `remove`, `clear` and `merge` change the map they are called on.
- Keys are strings or integers; iteration, `keys()`, `values()` and `entries()` go in
  key order, not insertion order.
- `get` returns `Some(value)` or `None`; indexing a missing key is a runtime error.

The full reference is in the documentation under Standard Library, Maps.
