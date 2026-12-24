// With an `else` a `when` over ints, strings, ranges and types is a value; as a
// statement it needs none
package main;

fn name(x: int) string {
    return when (x) {
        1 -> "one";
        2, 3 -> "two or three";
        in 4..10 -> "four to ten";
        else -> "many";
    };
}

fn kind(v: any) string => when (v) {
    is string -> "string";
    is int -> "int";
    else -> "other";
};

fn main() {
    println(name(1));
    println(name(3));
    println(name(7));
    println(name(70));
    println(kind("a"));
    println(kind(2));
    println(kind(2.5));
    val word = "b";
    val n = when (word) { "a" -> 1; "b" -> 2; else -> 0; };
    println(n);
    when (n) {
        2 -> println("statement without else");
    }
    val flag = n == 2;
    val t = when (flag) { true -> "yes"; false -> "no"; };
    println(t);
}
