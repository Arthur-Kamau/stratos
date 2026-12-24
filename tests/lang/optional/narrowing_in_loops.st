// The condition of a while loop narrows its body on every iteration; a loop that does not
// assign the optional keeps what was known before it
package main;

class Node {
    pub var label: string;
    pub var next: Node?;
    constructor(label: string) { this.label = label; this.next = None; }
}

fn main() {
    val a = Node("a");
    val b = Node("b");
    val c = Node("c");
    a.next = Some(b);
    b.next = Some(c);

    var cursor: Node? = Some(a);
    while cursor != None {
        println(cursor.label);
        cursor = cursor.next;
    }

    val head: Node? = Some(a);
    if head != None {
        for i in 0..2 {
            println("${i} ${head.label}");
        }
    }

    var count: int? = Some(3);
    while count != None {
        println(count * 10);
        if count > 1 { count = Some(count - 1); } else { count = None; }
    }
}
