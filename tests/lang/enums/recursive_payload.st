package main;

enum Expr {
    Num(v: int),
    Add(l: Expr, r: Expr),
    Neg(e: Expr)
}

fn eval(e: Expr) int {
    return when (e) {
        Expr.Num(v) -> v;
        Expr.Add(l, r) -> eval(l) + eval(r);
        Expr.Neg(x) -> 0 - eval(x);
    };
}

fn main() {
    println(eval(Expr.Add(Expr.Num(2), Expr.Neg(Expr.Num(5)))));
    val e = Expr.Add(Expr.Num(1), Expr.Num(2));
    val s = when (e) {
        Expr.Add(Expr.Num(a), Expr.Num(b)) -> "nums ${a} ${b}";
        else -> "other";
    };
    println(s);
    val t = when (Expr.Add(Expr.Num(1), Expr.Neg(Expr.Num(2)))) {
        Expr.Add(Expr.Num(a), Expr.Num(b)) -> "nums";
        Expr.Add(_, Expr.Neg(_)) -> "minus";
        else -> "other";
    };
    println(t);
}
