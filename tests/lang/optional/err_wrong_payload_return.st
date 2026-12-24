package main;

fn parse(text: string) Result<int, string> {
    if text == "" { return Err(404); }
    return Ok(1);
}

fn main() {
    println(parse(""));
}
