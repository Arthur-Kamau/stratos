package main;

use log;

class VisibilityTest {
    fn privateMethod() {
        println("Private method");
    }

    pub fn publicMethod() {
        println("Public method");
    }

    pub fn callPrivate() {
        this.privateMethod();
    }
}

fn main() {
    log.info("Hello from oop-class-visibility!");

    val t = VisibilityTest();
    t.publicMethod();
    // A private method is reached through a public one of the same class
    t.callPrivate();

    // Counter is declared in language.st, in the same package
    val c = Counter();
    c.increment();
    println("Counter: " + c.increment());

    // t.privateMethod();   // error: Member 'privateMethod' is private
    // c.bump();            // error: Member 'bump' is private
    println("Success!");
}
