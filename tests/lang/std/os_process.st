package main;

use os;

fn main() {
    println(os.getpid() > 0);
    println(os.getuid() >= 0);
    println(os.getcwd().length() > 0);
    os.exit(0);
    println("not reached");
}
