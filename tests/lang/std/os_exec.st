package main;

use os;

fn main() {
    println(os.exec("true", []).unwrap());
    println(os.exec("false", []).unwrap());
    println(os.execWithOutput("echo", ["hello", "world"]).unwrap().trim());
    println(os.exec("no-such-program-here", []).isErr());
    println(os.system("exit 3"));
    val child = os.spawn("sleep", ["0"]).unwrap();
    println(child.wait());
}
