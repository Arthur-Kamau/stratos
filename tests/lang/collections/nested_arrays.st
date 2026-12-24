package main;

fn main() {
    val g = [[1, 2], [3, 4]];
    println(g[1][0]);
    g[0][1] = 9;
    println(g);
    println(g[0]);
    var sum = 0;
    for row in g {
        for v in row {
            sum += v;
        }
    }
    println(sum);
}
