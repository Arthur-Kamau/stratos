package main;

fn main() {
    val a = Result.ok(3);
    val b = Result.err("boom");
    val c = Err("bang");
    when (a) {
        Ok(v) -> println(v);
        Err(e) -> println(e);
    }
    when (b) {
        Ok(v) -> println(v);
        Err(e) -> println(e);
    }
    println(c.isOk);
    println(c.error.message);
    val o = Optional.some(9);
    when (o) {
        Some(v) -> println(v);
        None -> println("none");
    }
}
