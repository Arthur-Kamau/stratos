package main;

fn fact(n: int) int {
    if n <= 1 {
        return 1;
    }
    return n * fact(n - 1);
}

fn fib(n: int) int => if (n < 2) n else fib(n - 1) + fib(n - 2);

fn isEven(n: int) bool {
    if n == 0 {
        return true;
    }
    return isOdd(n - 1);
}

fn isOdd(n: int) bool {
    if n == 0 {
        return false;
    }
    return isEven(n - 1);
}

fn main() {
    println(fact(10));
    println(fib(15));
    println(isEven(10));
    println(isOdd(10));
}
