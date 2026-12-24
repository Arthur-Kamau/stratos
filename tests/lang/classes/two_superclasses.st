package main;

class A {
}

class B {
}

class C : A, B {
}

fn main() {
    println("should not run");
}
