package main;

fn area(width: int, height: int) int {
    return width * height;
}

fn greet(name: string, greeting: string = "Hi") string {
    return "${greeting} ${name}";
}

fn total(first: int, ...rest: int) int {
    var sum = first;
    for r in rest {
        sum += r;
    }
    return sum;
}

fn twice(n: int) int => n * 2;

fn main() {
    println(area(2, 3));
    println(area(height: 4, width: 5));
    println(greet("a"));
    println(greet("a", "Yo"));
    println(greet(greeting: "Hey", name: "b"));
    println(total(1));
    println(total(1, 2, 3));
    val pair = [3, 4];
    println(area(...pair));
    println(total(...pair));
    // The piped value is the first argument
    println(5 |> twice());
    println(2 |> area(8));
    // A variable that holds a function is not judged by a function of the same name
    val area2 = fn(side: int) int => side * side;
    println(area2(3));
}
