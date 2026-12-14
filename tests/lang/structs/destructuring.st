package main;

struct P {
    name: string;
    age: int;
}

fn main() {
    val (a, b) = [1, 2];
    println(a + b);
    val p = P { name: "ada", age: 3 };
    val {name, age} = p;
    println(name);
    println(age);
}
