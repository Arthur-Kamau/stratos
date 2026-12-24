package main;

class Item {
    pub var n: int;

    constructor(n: int) {
        this.n = n;
    }
}

fn main() {
    var items: Array<Item> = [];
    items.push(Item(1));
    items.push(Item(2));
    println(items.length());
    var total = 0;
    for item in items {
        total += item.n;
    }
    println(total);
    println(items.pop().n);
    println(items.length());
}
