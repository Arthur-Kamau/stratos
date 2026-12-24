package main;

fn main() {
    val a = [10, 20, 30];
    for x in a {
        print(x);
        print(" ");
    }
    println("");
    var sum = 0;
    for x in a {
        sum += x;
    }
    println(sum);
    for i in 0..a.length() {
        print(a[i]);
    }
    println("");
    val nested = [[1, 2], [3, 4]];
    for row in nested {
        for v in row {
            print(v);
        }
    }
    println("");
    for w in ["x", "y"] {
        print(w);
    }
    println("");
}
