package main;

interface Named {
    fn name() string;
}

interface Priced {
    fn price() int;
}

class Book : Named, Priced {
    fn name() string {
        return "book";
    }
}

fn main() {
    println("should not run");
}
