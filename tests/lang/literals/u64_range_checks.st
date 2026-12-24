package main;

fn attempt(what: string, action: fn() void) {
    try {
        action();
        println("${what}: accepted");
    } catch (e) {
        println("${what}: ${e}");
    }
}

// What does not fit a sized integer type is an error, in a declaration and in a cast
fn main() {
    attempt("negative to u64", fn() { val x: u64 = 0 - 1; });
    attempt("u64 to i64", fn() { val x: i64 = 18446744073709551615; });
    attempt("big to int", fn() { val x: int = 9223372036854775808; });
    attempt("in range", fn() { val x: u64 = 18446744073709551615; });
    attempt("cast -1 to u64", fn() { println(-1 as u64); });
    attempt("cast 300 to u8", fn() { println(300 as u8); });
    attempt("cast 255 to u8", fn() { println(255 as u8); });
    attempt("cast big to i64", fn() { println(9223372036854775808 as i64); });
    attempt("cast double to u64", fn() { println(1.8e19 as u64); });
    attempt("cast huge double to u64", fn() { println(1.0e30 as u64); });
    println(-1 as? u64);
    println(7 as? u8);
}
