package main;

use io;

// The map methods beyond literals: called from main() in main.st.

fn printSection(num: int, title: string) void {
    println("\n" + num + ". " + title);
    println("-".repeat(40));
}

fn utilsDemo() void {
    printHeader("Map Utility Functions Demo");

    // =================================================================
    // 1. set, get, has, first, last
    // =================================================================
    printSection(1, "set(), get(), has(), first(), last()");

    var config: map<string, string> = {};
    config.set("host", "localhost");
    config.set("port", "8080");
    config["database"] = "mydb";
    config["timeout"] = "30";

    println("Configuration map with " + config.size() + " entries");
    println("  host: " + config["host"]);
    println("  get(\"port\"): " + config.get("port"));
    println("  get(\"missing\"): " + config.get("missing"));
    println("  get(\"missing\") ?: \"none\": " + (config.get("missing") ?: "none"));
    println("  has(\"database\"): " + config.has("database"));

    // first() and last() give the entries with the smallest and the largest key
    val first = config.first().unwrap();
    val last = config.last().unwrap();
    println("  first(): " + first.first + " = " + first.second);
    println("  last(): " + last.first + " = " + last.second);

    val empty: map<string, string> = {};
    println("\nEmpty map:");
    println("  first(): " + empty.first());
    println("  isEmpty(): " + empty.isEmpty());

    // =================================================================
    // 2. merge
    // =================================================================
    printSection(2, "merge() - Combining Maps");

    val defaults: map<string, string> = {"theme": "light", "language": "en", "notifications": "on"};
    val userPrefs: map<string, string> = {"theme": "dark", "fontSize": "14"};

    println("Default settings: " + defaults.keys().join(", "));
    println("User preferences: " + userPrefs.keys().join(", "));

    // A map is a value: `settings` is a copy, and merge changes only the copy
    var settings = defaults;
    settings.merge(userPrefs);
    println("\nMerged settings:");
    println("  Size: " + settings.size());
    println("  Keys: " + settings.keys().join(", "));
    println("  theme (overridden): " + settings["theme"]);
    println("  language (from defaults): " + settings["language"]);
    println("  fontSize (from user): " + settings["fontSize"]);
    println("  defaults still has theme: " + defaults["theme"]);

    // =================================================================
    // 3. entries, keys, values
    // =================================================================
    printSection(3, "entries(), keys(), values()");

    val user: map<string, string> = {"username": "alice", "email": "alice@example.com", "role": "admin"};

    println("Entries, in key order:");
    for entry in user.entries() {
        println("  " + entry.first + " -> " + entry.second);
    }
    println("Keys: " + user.keys().join(", "));
    println("Values: " + user.values().join(", "));

    // =================================================================
    // 4. containsValue
    // =================================================================
    printSection(4, "containsValue() - Search by Value");

    val inventory: map<string, string> = {"item1": "laptop", "item2": "mouse", "item3": "keyboard"};
    println("  containsValue(\"mouse\"): " + inventory.containsValue("mouse"));
    println("  containsValue(\"monitor\"): " + inventory.containsValue("monitor"));

    // =================================================================
    // 5. remove and clear
    // =================================================================
    printSection(5, "remove() and clear()");

    var cache: map<string, string> = {"user:123": "Alice", "user:456": "Bob", "user:789": "Charlie"};
    println("Cache entries: " + cache.size());
    cache.remove("user:456");
    println("After remove(\"user:456\"): " + cache.keys().join(", "));
    println("  has(\"user:456\"): " + cache.has("user:456"));
    cache.clear();
    println("After clear(): size " + cache.size() + ", isEmpty " + cache.isEmpty());

    // =================================================================
    // 6. Counting with a map
    // =================================================================
    printSection(6, "Practical: Counting Words");

    var counts: map<string, int> = {};
    for word in "the quick fox jumps over the lazy dog the end".split(" ") {
        counts[word] = (counts.get(word) ?: 0) + 1;
    }
    for word in counts {
        if counts[word] > 1 {
            println("  " + word + ": " + counts[word]);
        }
    }
    println("  distinct words: " + counts.size());

    // =================================================================
    // 7. Saving a map to a file and reading it back
    // =================================================================
    printSection(7, "Practical: Save and Restore");

    val state: map<string, string> = {"window_width": "1920", "window_height": "1080", "theme": "dark"};
    var lines: array<string> = [];
    for entry in state.entries() {
        lines.push(entry.first + "=" + entry.second);
    }

    val dir = io.tempDir("stratos-maps").unwrap();
    val path = io.join([dir, "app_state.dat"]);
    io.writeFile(path, lines.join("\n"));
    println("Saved " + lines.length() + " entries");

    var restored: map<string, string> = {};
    for line in io.readFile(path).unwrap().split("\n") {
        val parts = line.split("=");
        restored[parts[0]] = parts[1];
    }
    io.removeDirAll(dir);

    println("Restored state:");
    println("  Size: " + restored.size());
    println("  window_width: " + restored["window_width"]);
    println("  theme: " + restored["theme"]);
    println("  same as the original: " + (restored == state));

    printHeader("Map Utilities Demo Complete");
}
