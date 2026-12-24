package main;

use net;

fn main() {
    val four = net.parseIP("192.168.1.10").unwrap();
    println(four.isIPv4());
    println(four.isIPv6());
    println(four.toString());
    val six = net.parseIP("::1").unwrap();
    println(six.isIPv6());
    println(six.toString());
    println(net.parseIP("300.1.1.1").isErr());
    println(net.parseIP("example.com").isErr());
}
