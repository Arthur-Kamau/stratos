package main;

fn main() {
    for i in 0..5 {
        if i == 1 {
            continue;
        }
        if i == 3 {
            break;
        }
        print(i);
    }
    println("");
    var j = 0;
    while j < 2 {
        j += 1;
    }
    println(j);
}
