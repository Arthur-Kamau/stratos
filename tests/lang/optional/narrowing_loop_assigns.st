// A loop body runs again: what it assigns is not known to hold a value at its start
package main;

class Node {
    pub var label: string;
    pub var next: Node?;
    constructor(label: string) { this.label = label; this.next = None; }
}

fn main() {
    val a = Node("a");
    var cursor: Node? = Some(a);
    if cursor != None {
        for i in 0..3 {
            println(cursor.label);
            cursor = cursor.next;
        }
    }
}
