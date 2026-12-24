// A `when` used as a value over a type whose values cannot all be listed needs an `else`
package main;

fn main() {
    val x = 5;
    val m = when (x) {
        1 -> "One";
        5 -> "Five";
    };
    println(m);
}
