package main;

fn main() {
    val a = [3, 1, 2];
    println(a.length());
    println(a[0]);
    println(a[a.length() - 1]);
    println(a.contains(1));
    println(a.contains(9));
    println(a.indexOf(2));
    println(a.indexOf(9));
    println(a.first());
    println(a.last());
    println(a.isEmpty());
    a.forEach(fn(x: int) {
        print(x);
    });
    println("");
}
