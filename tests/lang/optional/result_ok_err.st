package main;

fn div(a: int, b: int) Result<int, string> {
    if b == 0 {
        return Err("divide by zero");
    }
    return Ok(a / b);
}

fn show(a: int, b: int) {
    when (div(a, b)) {
        Ok(v) -> println(v);
        Err(e) -> println(e);
    }
}

fn main() {
    show(4, 2);
    show(4, 0);
}
