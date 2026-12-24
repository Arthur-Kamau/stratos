package main;

fn f() string {
    try {
        throw "x";
    } catch (e) {
        return "from catch";
    } finally {
        println("finally first");
    }
}

fn main() {
    println(f());
}
