package main;

enum Level {
    Low,
    Mid,
    High
}

// An expression arm ends at the end of its line, at a ',' or at a ';'
fn name(level: Level) string {
    return when (level) {
        Level.Low -> "low"
        Level.Mid -> "mid"
        Level.High -> "high"
    };
}

fn size(n: int) string => when (n) {
    0 -> "none", 1 -> "one", in 2..=5 -> "few", else -> "many"
};

fn main() {
    println(name(Level.Low));
    println(name(Level.High));
    println(size(0) + " " + size(1) + " " + size(4) + " " + size(9));

    val mixed = when (3) {
        1 -> "a";
        2 -> "b",
        3 -> "c"
        else -> "z"
    };
    println(mixed);

    // Statement arms: calls and assignments, one per line
    var total = 0;
    for n in [1, 2, 3] {
        when (n) {
            1 -> total += 10
            2 -> println("two")
            else -> total += n
        }
    }
    println(total);

    val last = when (7) { 7 -> "seven", else -> "other" };
    println(last);
}
