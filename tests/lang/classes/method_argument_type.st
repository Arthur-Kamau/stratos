package main;

class Counter {
    pub var count: int = 0;
    pub fn add(by: int) int {
        this.count = this.count + by;
        return this.count;
    }
}

fn main() {
    val c = Counter();
    println(c.add("two"));
}
