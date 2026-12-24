package main;

class P {
    pub var x: int;

    constructor(x: int) {
        this.x = x;
    }

    pub fn dbl() int {
        return this.x * 2;
    }
}

fn sq(n: int) int {
    return n * n;
}

fn main() {
    val n = 5;
    val s = "str";
    val b = true;
    val arr = [1, 2];
    val p = P(4);
    println("$n $s $b");
    println("${n * 2} ${s + "!"} ${n > 3}");
    println("${arr[0]} ${arr.length()}");
    println("$n$s");
    println("a${n}b");
    println("cost: \$${n}");
    println("${if (n > 3) "big" else "small"}");
    println("$arr");
    println("${sq(n)} ${s.toUpper()}");
    println("${p.x} ${p.dbl()}");
}
