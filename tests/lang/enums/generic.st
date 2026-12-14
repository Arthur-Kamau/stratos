package main;

enum Maybe<T> {
    Just(v: T),
    Nothing
}

fn main() {
    val s = Maybe.Just(3);
    when (s) {
        Maybe.Just(v) -> println(v);
        Maybe.Nothing -> println("nothing");
    }
}
