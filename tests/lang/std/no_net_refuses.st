package main;

use net;
use os;

// STRATOS_NO_NET=1 turns off everything that opens a socket or resolves a name
fn main() {
    println(net.parseIP("127.0.0.1").isOk());
    os.setenv("STRATOS_NO_NET", "1");
    println("before");
    net.listenTCP("127.0.0.1", 0);
    println("should not get here");
}
