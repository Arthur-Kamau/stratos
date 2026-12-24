package main;

class User {
    pub var name: string;

    constructor(name: string) {
        this.name = name;
    }
}

fn find(id: int) User? {
    if id == 1 {
        return Some(User("ada"));
    }
    return None;
}

fn main() {
    println("should not run");
    val user = find(2);
    println(user.name);
}
