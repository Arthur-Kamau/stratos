package main;

class Vault {
    var secret: int;

    constructor(secret: int) {
        this.secret = secret;
    }

    fn reveal() int {
        return this.secret;
    }

    pub fn open() int {
        return this.reveal();
    }

    pub fn same(other: Vault) bool {
        return this.reveal() == other.reveal();
    }
}

fn main() {
    val v = Vault(7);
    println(v.open());
    println(v.same(Vault(7)));
}
