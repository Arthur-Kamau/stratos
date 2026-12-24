package main;

fn area(width: int, height: int) int {
    return width * height;
}

fn greet(name: string, greeting: string = "Hi") string {
    return "${greeting} ${name}";
}

fn total(first: int, ...rest: int) int {
    return first;
}

fn main() {
    println("should not run");
    println(area(2));
    println(area(2, 3, 4));
    println(greet());
    println(greet("a", "b", "c"));
    println(greet(nme: "a"));
    println(greet(greeting: "Yo"));
    println(total());
}
