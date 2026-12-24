package main;

fn main() {
    for i in 0..3 {
        for j in 0..3 {
            if j == 2 {
                break;
            }
            if i == 1 {
                continue;
            }
            print("${i}${j} ");
        }
    }
    println("");
    var k = 0;
    loop {
        k++;
        var m = 0;
        loop {
            m++;
            if m == 2 {
                break;
            }
        }
        if k == 3 {
            break;
        }
    }
    println(k);
}
