package main;

use async;

class Loader {
    pub var prefix: string;

    constructor(prefix: string) {
        this.prefix = prefix;
    }

    pub async fn load(name: string) string {
        await async.delay(5);
        return "${this.prefix}/${name}";
    }

    pub async fn loadTwo() string {
        val a = await this.load("a");
        val b = await this.load("b");
        return a + "," + b;
    }
}

async fn main() {
    val loader = Loader("data");
    println(await loader.load("x"));
    println(await loader.loadTwo());
}
