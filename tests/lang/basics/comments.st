package main;

// leading comment
/* block
   comment */
fn main() {
    // inside
    println("a"); // trailing
    /* inline */ println("b");
    println("// not a comment");
    println("/* nor this */");
    /** doc block */
    println("c");
}
