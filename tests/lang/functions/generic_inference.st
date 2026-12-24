package main;

fn first<T>(xs: array<T>) T {
    return xs[0];
}

fn pair<A, B>(a: A, b: B) string {
    return "${a}:${b}";
}

fn main() {
    println(first([4, 5]));
    println(first<string>(["a", "b"]));
    println(pair(1, "x"));
    println(pair<bool, int>(true, 2));
}
