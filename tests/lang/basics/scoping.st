package main;

var g = 10;
val K = 3;

fn bump() {
    g += 1;
}

fn main() {
    val x = 1;
    {
        val x = 2;
        println(x);
    }
    println(x);
    if true {
        val x = 3;
        println(x);
    }
    for i in 0..1 {
        val x = 4;
        println(x);
    }
    println(x);
    bump();
    bump();
    println(g);
    println(K);
    var y = 5;
    {
        y = 6;
    }
    println(y);
}
