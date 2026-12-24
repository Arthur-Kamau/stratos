package main;

fn t(s: string) bool {
    println(s);
    return true;
}

fn f(s: string) bool {
    println(s);
    return false;
}

fn main() {
    println(f("a") && t("b"));
    println(t("c") || f("d"));
    println(t("e") && f("g"));
    println(f("h") || t("i"));
}
