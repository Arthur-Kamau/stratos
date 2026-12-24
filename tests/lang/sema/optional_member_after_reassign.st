package main;

class User {
    pub var name: string;

    constructor(name: string) {
        this.name = name;
    }
}

fn find(id: int) User? {
    return None;
}

fn main() {
    println("should not run");
    var user = find(1);
    if user != None {
        user = find(2);
        // Assigned again: it may be None once more
        println(user.name);
    }
}
