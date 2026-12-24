package main;

fn parse(s: string) Result<int, string> {
    if s == "1" {
        return Ok(1);
    }
    return Err("bad: ${s}");
}

fn main() {
    val a = parse("1");
    val b = parse("x");
    println(a.isOk);
    println(b.isOk);
    println(a.unwrap() + 1);
    when (b) {
        Ok(v) -> println(v);
        Err(e) -> println(e);
    }
}
