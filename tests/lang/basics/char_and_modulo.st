package main;

fn digit(c: char) int {
    if c >= "0" && c <= "9" {
        return c.charCodeAt(0) - 48;
    }
    return -1;
}

fn next() int {
    println("called");
    return 1;
}

fn main() {
    val s = "a7";
    println(digit(s[1]));
    println(digit(s[0]));
    println(s[0].toUpper());
    println("A".charCodeAt(0));
    println(7.5 % 2.0);
    println(-7.5 % 2);
    println(10 % 4.0);
    println((42).toString() + "!");
    println((1.5).toString() + "!");
    println(true.toString() + "!");
    val once = [next(), 2, 3];
    println(once);
    val mixed = ["count", 42, true];
    println(mixed);
    println(mixed.length());
    val nums = [1, 2.5];
    println(nums);
    val copy = once.clone();
    copy.push(4);
    println(once.length());
    println(copy.length());
}
