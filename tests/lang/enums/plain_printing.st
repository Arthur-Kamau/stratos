package main;

use os;
use log;

enum Color {
    Red,
    Green,
    Blue,
    Custom(r: int, g: int, b: int)
}

fn describe(c: Color) string {
    return "colour ${c}";
}

// A plain enum value prints as its name, like a value with a payload does
fn main() {
    val c = Color.Red;
    println(c);
    println(Color.Green);
    println("${c} and ${Color.Blue}");
    println(Color.Custom(1, 2, 3));
    println(describe(Color.Blue));
    println([Color.Red, Color.Green]);
    var list: array<Color> = [];
    list.push(Color.Blue);
    println(list);
    println("joined: " + c);

    // Its ordinal is still there
    println(c as int);
    println(Color.Blue as int);
    println(c == Color.Red);

    // Enums of std modules, and what a std function returns
    println(log.LogLevel.WARN);
    val platform = os.platform();
    println(platform == os.Platform.LINUX || platform == os.Platform.MACOS || platform == os.Platform.WINDOWS);
    println("${platform}".startsWith("Platform."));
}
