package main;

fn main() {
    for x in [3, 4] {
        when (x) {
            in [1, 3, 7] -> println("listed");
            else -> println("not listed");
        }
    }
}
