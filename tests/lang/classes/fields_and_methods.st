package main;

class Counter {
    var count: int;
    pub val name: string;

    constructor(name: string) {
        this.name = name;
        this.count = 0;
    }

    pub fn inc() {
        this.count += 1;
    }

    pub fn add(n: int) Counter {
        this.count += n;
        return this;
    }

    pub fn get() int {
        return this.count;
    }

    fn secret() int {
        return 42;
    }

    pub fn reveal() int {
        return this.secret();
    }
}

fn main() {
    val c = Counter("c1");
    c.inc();
    c.inc();
    println(c.get());
    println(c.name);
    println(c.add(3).add(4).get());
    println(c.reveal());
    val e = Counter("c2");
    println(e.get());
    println(e.name);
}
