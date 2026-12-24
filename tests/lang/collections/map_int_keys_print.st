package main;

fn main() {
    val names = {2: "two", 10: "ten", 1: "one"};
    println(names);
    println(names.keys());
    for k in names {
        println(k + 1);
    }
    println(names[10]);
    println(names.first());
    var scores: map<int, int> = {};
    scores[7] = 70;
    scores[3] = 30;
    println(scores);
    val words = {"1": "text key"};
    println(words);
}
