package main;

enum Color {
    Red,
    Green,
    Blue
}

fn find(id: int) int? {
    if id == 1 {
        return Some(7);
    }
    return None;
}

fn parse(s: string) Result<int, string> {
    if s == "1" {
        return Ok(1);
    }
    return Err("not a number: ${s}");
}

fn main() {
    // Every variant
    val a = when (Color.Blue) {
        Color.Red -> "red";
        Color.Green -> "green";
        Color.Blue -> "blue";
    };
    // Some variants and an else
    val b = when (Color.Green) {
        Color.Red -> "red";
        else -> "not red";
    };
    val c = when (find(1)) {
        Some(n) -> n * 2;
        None -> 0;
    };
    val d = when (parse("x")) {
        Ok(n) -> "ok ${n}";
        Err(e) -> e;
    };
    println("${a} ${b} ${c} ${d}");

    // As a statement, a `when` may leave cases out
    when (Color.Red) {
        Color.Green -> println("green");
    }
    when (find(2)) {
        Some(n) -> println(n);
    }
    println("done");
}
