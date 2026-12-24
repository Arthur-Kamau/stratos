package main;

fn main() {
    var total = 0;
    for n in [1, 2, 3] {
        when (n) {
            2 -> {
                println("block");
                total += 10;
            }
            else -> total += 1;
        }
    }
    println(total);
}
