// What the payload checks accept: the declared type, numbers for numbers, values whose
// type is not certain, and Err("text") where the error type is Error
package main;

fn half(n: int) float? {
    if n % 2 == 0 { return Some(n / 2); }
    return None;
}

fn parse(text: string) Result<int, Error> {
    if text == "" { return Err("empty"); }
    return Ok(text.length());
}

fn label(n: int) Result<string, string> {
    val shown = "n=${n}";
    if n < 0 { return Err("negative"); }
    return Ok(shown);
}

fn pick(values: array<int>, i: int) int? {
    if i < values.length() { return values[i]; }
    return None;
}

fn main() {
    println(half(4));
    println(half(3));
    println(parse("abc").unwrap());
    println(parse("").isErr());
    println(label(2).unwrap());
    println(pick([5, 6], 1));
    val a: int? = 3;
    val b: Optional<string> = Some("b");
    val c: Result<float, string> = Ok(1);
    println(a);
    println(b);
    println(c.isOk());
}
