package main;

// Integers are 64-bit: this is one more than the largest (a u64 holds up to
// 18446744073709551615; 9223372036854775808, one more than the largest i64, is a u64)
fn main() {
    val x = 18446744073709551616;
    println(x);
}
