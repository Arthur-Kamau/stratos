package main;

fn find(xs: array<int>) int {
    var i = 0;
    loop {
        if xs[i] > 10 {
            break;
        }
        i = i + 1;
    }
}

fn main() {
    println(find([1, 20]));
}
