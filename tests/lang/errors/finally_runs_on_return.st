package main;

fn f() int {
    try {
        return 1;
    } finally {
        println("finally");
    }
}

fn main() {
    println(f());
}
