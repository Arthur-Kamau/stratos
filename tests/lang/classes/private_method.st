package main;

class Vault {
    var secret: int;

    constructor() {
        this.secret = 7;
    }

    fn reveal() int {
        return this.secret;
    }

    pub fn open() int {
        return this.reveal();
    }
}

fn main() {
    val v = Vault();
    println(v.open());
    println(v.reveal());
}
