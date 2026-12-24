package main;

fn find(id: int) Optional<int> {
    if id % 2 == 0 {
        return Some(id);
    }
    return None;
}

fn get(id: int) int {
    val v = expect find(id) else {
        return -1;
    };
    return v + 1;
}

fn main() {
    println(get(2));
    println(get(3));
    for i in 0..5 {
        val v = expect find(i) else {
            continue;
        };
        print(v);
    }
    println("");
}
