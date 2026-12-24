package main;

class Animal {
    pub fn speak() string {
        return "...";
    }
}

class Dog : Animal {
    pub override fn spaek() string {
        return "woof";
    }
}

fn main() {
    println("should not run");
}
