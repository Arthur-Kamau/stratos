package main;

class Person {
    pub var name: string;
    pub var age: int;
    constructor(name: string, age: int = 1) {
        this.name = name;
        this.age = age;
    }
}

fn main() {
    val p = Person("Ann", years: 30);
    println(p.name);
}
