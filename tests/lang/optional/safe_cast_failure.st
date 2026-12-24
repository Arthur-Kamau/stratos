package main;

fn main() {
    val bad = "abc" as? int;
    println("bad: ${bad}");
    println(bad == None);
    val good = "42" as? int;
    println(good ?: 0);
}
