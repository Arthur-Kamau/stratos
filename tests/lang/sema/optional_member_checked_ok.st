package main;

class Node {
    pub var data: int;
    pub var next: Node?;

    constructor(data: int) {
        this.data = data;
        this.next = None;
    }

    pub fn nextValue() int {
        if this.next != None {
            return this.next.data;
        }
        return -1;
    }
}

class User {
    pub var name: string;

    constructor(name: string) {
        this.name = name;
    }

    pub fn shout() string {
        return this.name + "!";
    }
}

fn find(id: int) User? {
    if id == 1 {
        return Some(User("ada"));
    }
    return None;
}

fn describe(id: int) string {
    val user = find(id);
    // After leaving on None, the value is there
    if user == None {
        return "nobody";
    }
    return user.name;
}

fn main() {
    val user = find(1);
    if user != None {
        println(user.name);
    }
    if user.isSome() {
        println(user.shout());
    }
    if user != None && user.name == "ada" {
        println("and: ${user.name}");
    }
    if user == None || user.name == "ada" {
        println("or");
    }
    println(if (user != None) user.name else "none");
    println(describe(1));
    println(describe(2));

    // Safe navigation and the methods of Optional need no check
    val missing = find(2);
    println(missing?.name);
    println(missing?.name ?: "anonymous");
    println(missing.isNone());
    println(find(1).unwrap().name);

    var cursor: Node? = Some(Node(1));
    val second = Node(2);
    if cursor != None {
        cursor.next = Some(second);
        println(cursor.nextValue());
    }
    var sum = 0;
    while cursor != None {
        sum += cursor.data;
        cursor = cursor.next;
    }
    println(sum);
}
