package main;

class Person {
    pub var name: string;
    pub var age: int;
    constructor(name: string, age: int) {
        this.name = name;
        this.age = age;
    }
}

fn main() {
    val p = Person("Ann", "thirty");
    println(p.name);
}
