package main;

fn find(id: int) Result<int, string> {
    return Err("no");
}

// The else block of expect has to leave: after it there is no value to go on with
fn main() {
    val v = expect find(1) else (e) {
        println("failed: ${e}");
    };
    println(v);
}
