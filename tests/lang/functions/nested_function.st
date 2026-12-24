package main;

fn main() {
    fn inner(x: int) int {
        return x + 1;
    }
    println(inner(1));
    println(inner(inner(1)));
}
