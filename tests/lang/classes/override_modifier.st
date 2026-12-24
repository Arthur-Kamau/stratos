package main;

interface Named {
    fn name() string;
}

class Animal {
    pub fn speak() string {
        return "...";
    }

    pub fn legs() int {
        return 4;
    }
}

class Dog : Animal, Named {
    pub override fn speak() string {
        return "woof (was " + super.speak() + ")";
    }

    pub override fn name() string {
        return "dog";
    }
}

class Puppy : Dog {
    // The method comes from the grandparent
    pub override fn legs() int {
        return super.legs();
    }
}

fn main() {
    val d = Dog();
    println(d.speak());
    println(d.name());
    println(d.legs());
    println(Puppy().legs());
    println(Puppy().speak());
}
