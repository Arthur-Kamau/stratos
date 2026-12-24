package main;

enum Light {
    Red,
    Green,
    Off(reason: string)
}

fn isNone(o: int?) bool {
    when (o) {
        Some(_) -> return false;
        None -> return true;
    }
}

fn describe(r: Result<int, string>) string {
    when (r) {
        Ok(v) -> return "ok ${v}";
        Err(e) -> return "err ${e}";
    }
}

fn yesNo(b: bool) string {
    when (b) {
        true -> return "yes";
        false -> return "no";
    }
}

fn go(l: Light) string {
    when (l) {
        Light.Red -> return "stop";
        Light.Green -> return "go";
        Light.Off(reason) -> return "off: ${reason}";
    }
}

fn sign(n: int) int {
    if n > 0 {
        return 1;
    } else if n < 0 {
        return -1;
    } else {
        return 0;
    }
}

fn firstBig(xs: array<int>) int {
    var i = 0;
    loop {
        if xs[i] > 10 {
            return xs[i];
        }
        i = i + 1;
    }
}

fn mustBePositive(n: int) int {
    if n > 0 {
        return n;
    }
    throw "not positive";
}

fn guarded(n: int) int {
    try {
        return mustBePositive(n);
    } catch (e) {
        return -1;
    }
}

fn main() {
    println(isNone(None));
    println(isNone(Some(1)));
    println(describe(Ok(3)));
    println(describe(Err("bad")));
    println(yesNo(true));
    println(go(Light.Green));
    println(go(Light.Off("night")));
    println(sign(-5));
    println(firstBig([1, 20, 3]));
    println(guarded(4));
    println(guarded(-4));
}
