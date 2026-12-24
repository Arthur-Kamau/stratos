package main;

enum Color {
    Red,
    Green,
    Blue
}

// A `when` used as a value must cover every variant or have an else
fn name(c: Color) string {
    return when (c) {
        Color.Red -> "red";
        Color.Green -> "green";
    };
}

fn main() {
    println("should not run");
    println(name(Color.Blue));
}
