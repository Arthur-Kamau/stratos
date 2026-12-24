package main;

// u64 holds 0..18446744073709551615
fn main() {
    val max: u64 = 18446744073709551615;
    println(max);
    val big: u64 = 9223372036854775808;
    println(big);
    println(big - 1);
    println(big - 1 + big == max);
    println(max / 2);
    println(max % 1000);
    println(max > big);
    println(big > 9223372036854775807);
    println(max == 18446744073709551615);
    println(max != big);
    println(4294967296 * 4294967295);

    // Unsigned arithmetic wraps at 2^64
    println(max + 1);
    println(max * 2);
    println(big * 2);

    // The signed range is unchanged
    val low: i64 = -9223372036854775808;
    println(low);
    println(low + 1);
    println(-big == low);

    val n: usize = 12345678901234567890;
    println("n = ${n}");
    println(n as double > 1.0e19);
    println("18446744073709551615" as u64 == max);
    println(max as string);

    val text = "" + max;
    println(text.length());
}
