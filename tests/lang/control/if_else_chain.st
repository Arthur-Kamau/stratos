package main;

fn grade(n: int) string {
    if n >= 90 {
        return "A";
    } else if n >= 80 {
        return "B";
    } else if n >= 70 {
        return "C";
    } else {
        return "F";
    }
}

fn main() {
    println(grade(95));
    println(grade(85));
    println(grade(75));
    println(grade(10));
    if (1 < 2) {
        println("parenthesised");
    }
    if 1 < 2 && 2 < 3 {
        println("compound");
    }
    if 1 > 2 {
        println("not printed");
    }
    var n = 0;
    if true {
        if false {
            n = 1;
        } else {
            n = 2;
        }
    }
    println(n);
}
