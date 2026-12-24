package main;

fn main() {
    for i in 0..3 {
        try {
            if i == 1 {
                continue;
            }
            if i == 2 {
                break;
            }
            println("iter ${i}");
        } finally {
            println("finally ${i}");
        }
    }
    println("done");
}
