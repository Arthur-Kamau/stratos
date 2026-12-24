package main;

fn len(s: string?) int {
    if s != None { return s.length(); }
    return 0;
}
fn inc(x: int?) int {
    if x != None { return x + 1; }
    return -1;
}
fn first(a: array<int>?) int {
    if a == None { return -1; }
    return a[0] + a.length();
}
fn main() {
    println(len("abc"));
    println(len(Some("abcd")));
    println(len(None));
    println(inc(4));
    println(inc(Some(5)));
    println(inc(None));
    println(first([7, 8]));
    println(first(None));
    val m: map<string, int> = {"a": 1};
    val g = m.get("a");
    if g != None { println(g * 2); }
    var name: string? = Some("zed");
    if name != None { println(name.toUpper() + "!"); println("${name}"); }
    val f: float? = Some(1.5);
    if f != None { println(f * 2.0); println(f > 1.0); }
    val b: bool? = Some(true);
    if b != None { if b { println("b"); } }
    // Optional's own members still see the Optional, and patterns still match
    val o: int? = Some(9);
    if o != None {
        println(o.unwrap() + o.unwrapOr(0));
        println(o.isSome());
        when (o) {
            Some(v) -> println("Some ${v}");
            None -> println("None");
        }
        println(inc(o));
    }
    if o.isSome() { println(o - 1); }
    // After an early exit
    val w: string? = Some("late");
    if w == None { return; }
    println(w.length());
    println(w + "r");
}
