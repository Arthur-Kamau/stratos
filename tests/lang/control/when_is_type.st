package main;

fn kind(c: any) string {
    return when (c) {
        is string -> "string";
        is int -> "int";
        else -> "other";
    };
}

fn main() {
    println(kind("s"));
    println(kind(1));
    println(kind(true));
}
