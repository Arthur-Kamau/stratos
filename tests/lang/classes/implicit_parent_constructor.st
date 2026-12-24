package main;

class Base {
    pub var log: Array<string>;
    pub var ready: bool;

    constructor() {
        this.log = ["Base"];
        this.ready = true;
    }
}

// No super(...) call: the parent's constructor, which needs no arguments, runs first
class Middle : Base {
    pub var level: int;

    constructor(level: int) {
        this.log.push("Middle");
        this.level = level;
    }
}

class Leaf : Middle {
    constructor() {
        super(7);
        this.log.push("Leaf");
    }
}

// No constructor of its own
class Plain : Base {
    pub fn describe() string {
        return "plain, ready: ${this.ready}";
    }
}

class Named {
    pub var name: string;

    constructor(name: string) {
        this.name = name;
    }
}

// The parent's constructor needs an argument: it runs only when super(...) calls it
class Pet : Named {
    constructor() {
        this.name = "set by hand";
    }
}

fn main() {
    println(Middle(3).log);
    val leaf = Leaf();
    println(leaf.log);
    println(leaf.level);
    println(leaf.ready);
    println(Plain().describe());
    println(Pet().name);
}
