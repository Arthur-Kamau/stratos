package main;

fn div(a: int, b: int) Result<int, string> {
    if b == 0 {
        return Err("divide by zero");
    }
    return Ok(a / b);
}

fn run(b: int) {
    val r = expect div(10, b) else {
        println("failed");
        return;
    };
    println(r);
}

fn main() {
    run(2);
    run(0);
}
