package main;

class NotFound {
    pub var id: int;

    constructor(id: int) {
        this.id = id;
    }
}

fn find(id: int) Result<int, string> {
    if id > 0 {
        return Ok(id * 10);
    }
    return Err("bad id ${id}");
}

fn lookup(id: int) int? {
    if id == 2 {
        return None;
    }
    return Some(100);
}

fn load(id: int) int {
    if id > 50 {
        throw NotFound(id);
    }
    return id;
}

fn divide(a: int, b: int) int {
    return a / b;
}

// `expect e else (name) { ... }` names what went wrong: the value of the Err, the thrown
// value, or None
fn describe(id: int) string {
    val found = expect find(id) else (problem) {
        return "find: ${problem}";
    };
    val looked = expect lookup(id) else (nothing) {
        return "lookup: ${nothing}";
    };
    val loaded = expect load(found) else (thrown) {
        return "load: not found ${thrown.id}";
    };
    return "ok ${found} ${looked} ${loaded}";
}

fn main() {
    println(describe(-3));
    println(describe(2));
    println(describe(1));
    println(describe(9));

    // The name belongs to the block only
    val problem = "outer";
    for id in [0, 1] {
        val v = expect find(id) else (problem) {
            println("skipped: ${problem}");
            continue;
        };
        println("value ${v}, ${problem}");
    }

    // A runtime error is an Error
    val q = expect divide(10, 0) else (e) {
        println("error: ${e.message}");
        return;
    };
    println(q);
}
