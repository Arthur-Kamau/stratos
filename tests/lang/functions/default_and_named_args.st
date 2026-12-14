package main;

fn greet(name: string, greeting: string = "Hi") string {
    return "${greeting} ${name}";
}

fn main() {
    println(greet("B"));
    println(greet(name: "B", greeting: "Yo"));
    println(greet(greeting: "Hey", name: "C"));
}
