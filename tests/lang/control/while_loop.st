package main;

fn main() {
    var i = 3;
    while i > 0 {
        print(i);
        i--;
    }
    println("");
    while (i < 2) {
        i++;
    }
    println(i);
    var n = 0;
    while true {
        n += 1;
        if n % 2 == 0 {
            continue;
        }
        if n > 7 {
            break;
        }
        print(n);
    }
    println("");
    while false {
        println("never");
    }
    println("done");
}
