package main;

fn nothing() { }

fn early(n: int) {
    if n > 0 {
        println("positive");
        return;
    }
    println("not positive");
}

fn explicit() void {
    println("explicit void");
}

fn firstNegative(xs: array<int>) int {
    for x in xs {
        if x < 0 {
            return x;
        }
    }
    return 0;
}

fn main() {
    nothing();
    early(1);
    early(0);
    explicit();
    println(firstNegative([3, -4, -5]));
    println(firstNegative([1]));
}
