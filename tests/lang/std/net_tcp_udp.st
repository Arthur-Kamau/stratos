package main;

use net;
use strings;

// Sockets on 127.0.0.1 only, on ports the system picks (port 0)
fn main() {
    val listener = net.listenTCP("127.0.0.1", 0).unwrap();
    println(listener.port > 0);
    go fn() {
        val conn = listener.accept().unwrap();
        val text = conn.readString(100);
        conn.writeString("echo:" + text);
        conn.close();
    };
    val conn = net.dialTCP("127.0.0.1", listener.port).unwrap();
    println(conn.writeString("ping"));
    var buffer = strings.toBytes("................");
    val n = conn.read(buffer);
    println(n);
    println(strings.fromBytes(buffer).substring(0, n));
    println(conn.read(buffer));
    conn.close();
    listener.close();
    println(listener.accept().isErr());

    val generic = net.listen("tcp", "127.0.0.1:0").unwrap();
    val client = net.dial("tcp", "127.0.0.1:${generic.port}").unwrap();
    val served = generic.accept().unwrap();
    client.write(strings.toBytes("bytes"));
    println(served.readString(16));
    served.setTimeout(30);
    println(served.readString(16) == "");
    client.close();
    served.close();
    generic.close();

    val udp = net.listenUDP("127.0.0.1", 0).unwrap();
    val sender = net.dialUDP("127.0.0.1", udp.port).unwrap();
    println(sender.writeTo(strings.toBytes("dgram"), "127.0.0.1", udp.port));
    var packet = strings.toBytes("..........");
    val got = udp.readFrom(packet);
    println(got.first);
    println(strings.fromBytes(packet).substring(0, got.first));
    println(got.second.startsWith("127.0.0.1:"));
    udp.close();
    sender.close();

    println(net.dial("tcp", "no-port").isErr());
    println(net.dial("carrier-pigeon", "127.0.0.1:1").isErr());
    println(net.resolveTCPAddr("127.0.0.1:8080").unwrap().toString());
    println(net.lookupHost("127.0.0.1").unwrap());
}
