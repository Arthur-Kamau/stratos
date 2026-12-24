package main;

class NotFound {
    pub var what: string;

    constructor(what: string) {
        this.what = what;
    }
}

fn find(key: string) {
    throw NotFound(key);
}

fn main() {
    try {
        try {
            find("k1");
        } catch (e: string) {
            println("wrong clause");
        }
    } catch (e: NotFound) {
        println("outer caught ${e.what}");
    }

    try {
        throw "plain";
    } catch (e: NotFound) {
        println("wrong clause");
    } catch (e: string) {
        println("string: ${e}");
    }
}
