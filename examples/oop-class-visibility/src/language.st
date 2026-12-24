package main;

// A second class in the same package (main.st uses it). Methods without `pub` are
// private: only the class's own methods may call them.
class Counter {
    var count: int;

    constructor() {
        this.count = 0;
    }

    fn bump() {
        this.count = this.count + 1;
    }

    pub fn increment() int {
        this.bump(); // private, called from inside the class
        return this.count;
    }
}
