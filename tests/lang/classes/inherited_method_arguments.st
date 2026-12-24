// The parameters of an inherited method are checked through the child class
package main;

class Animal {
    pub var name: string = "";
    pub fn rename(name: string) void { this.name = name; }
}

class Dog : Animal {
    pub fn bark() string => "${this.name} barks";
}

fn main() {
    val d = Dog();
    d.rename("Rex", "Max");
}
