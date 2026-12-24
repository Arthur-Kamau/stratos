package main;

class Animal {
    pub var name: string;

    constructor(name: string) {
        this.name = name;
    }

    pub fn speak() string {
        return "${this.name} makes a sound";
    }
}

class Dog : Animal {
    constructor(name: string) {
        this.name = name;
    }

    pub fn speak() string {
        return "${this.name} barks";
    }
}

class Puppy : Dog {
    constructor(name: string) {
        this.name = name;
    }

    pub fn speak() string {
        return "${this.name} yips";
    }
}

fn main() {
    val zoo: array<Animal> = [Animal("generic"), Dog("rex"), Puppy("bit")];
    for z in zoo {
        println(z.speak());
    }
}
