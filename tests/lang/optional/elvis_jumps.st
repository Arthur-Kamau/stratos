package main;

fn label(opt: string?) string {
    val v = opt ?: return "missing";
    return "got ${v}";
}

fn need(opt: int?) int {
    val v = opt ?: throw "nothing there";
    return v * 2;
}

fn main() {
    println(label(Some("x")));
    println(label(None));
    println(need(Some(4)));
    try {
        println(need(None));
    } catch (e) {
        println("caught: ${e}");
    }
    val items: array<int?> = [Some(1), None, Some(3), None, Some(5)];
    var sum = 0;
    for item in items {
        val n = item ?: continue;
        sum = sum + n;
    }
    println(sum);
    var seen = 0;
    for item in items {
        val n = item ?: break;
        seen = seen + n;
    }
    println(seen);
}
