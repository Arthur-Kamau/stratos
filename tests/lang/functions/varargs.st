package main;

fn sum(...nums: int) int {
    var t = 0;
    for n in nums {
        t += n;
    }
    return t;
}

fn main() {
    println(sum());
    println(sum(1, 2, 3));
    val xs = [4, 5];
    println(sum(...xs));
}
