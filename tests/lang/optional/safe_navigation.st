package main;

class User {
    pub var name: string;

    constructor(n: string) {
        this.name = n;
    }
}

fn lookup(id: int) Optional<User> {
    if id == 1 {
        return Some(User("ada"));
    }
    return None;
}

fn main() {
    println(lookup(1)?.name ?: "nobody");
    println(lookup(2)?.name ?: "nobody");
}
