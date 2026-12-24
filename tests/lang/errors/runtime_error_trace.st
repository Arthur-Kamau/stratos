package main;

fn ratio(a: int, b: int) int {
    return a / b;
}

fn average(values: Array<int>, count: int) int {
    var total = 0;
    for v in values {
        total += v;
    }
    return ratio(total, count);
}

fn main() {
    println(average([2, 4], 2));
    // A caught error leaves no trace behind
    try {
        println(average([1], 0));
    } catch (e) {
        println("caught: ${e.message}");
    }
    println(average([], 0));
}
