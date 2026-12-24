package main;

use math;

fn main() {
    println(math.isEven(4));
    println(math.isOdd(4));
    println(math.factorial(5));
    println(math.factorial(0));
    println(math.gcd(12, 18));
    println(math.lcm(4, 6));
    println(math.isPrime(7));
    println(math.isPrime(9));
    println(math.isPrime(1));
    println(math.clamp(15.0, 0.0, 10.0));
    println(math.clamp(-1.0, 0.0, 10.0));
    println(math.clamp(5.0, 0.0, 10.0));
    println(math.lerp(0.0, 10.0, 0.5));
}
