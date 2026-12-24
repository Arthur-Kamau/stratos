package main;

interface Named {
    fn name() string;
}

interface Priced {
    fn price() int;
}

class Thing {
    pub var id: int;

    constructor(id: int) {
        this.id = id;
    }

    pub fn describe() string {
        return "thing ${this.id}";
    }
}

class Book : Thing, Named, Priced {
    constructor(id: int) {
        super(id);
    }

    fn name() string {
        return "book";
    }

    fn price() int {
        return 12;
    }
}

fn label(n: Named) string {
    return n.name();
}

fn main() {
    val b = Book(3);
    println(b.describe());
    println(label(b));
    println(b.price());
    when (b) {
        is Priced -> println("priced");
        else -> println("not priced");
    }
    when (b) {
        is Thing -> println("a thing");
        else -> println("not a thing");
    }
}
