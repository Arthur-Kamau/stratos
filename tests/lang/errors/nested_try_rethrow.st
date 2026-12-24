package main;

fn main() {
    try {
        try {
            throw "inner";
        } catch (e) {
            println("inner caught ${e}");
            throw "rethrown";
        } finally {
            println("inner finally");
        }
    } catch (e) {
        println("outer caught ${e}");
    } finally {
        println("outer finally");
    }
    try {
        println("no throw");
    } catch (e) {
        println("not run");
    } finally {
        println("finally without throw");
    }
}
