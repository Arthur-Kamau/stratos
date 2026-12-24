package main;

use crypto;
use strings;

fn main() {
    val h = crypto.newHash("sha256");
    h.updateString("hello ");
    h.update(strings.toBytes("world"));
    println(h.digestHex());
    println(h.digestHex() == crypto.sha256String("hello world"));
    println(h.digest().length());
    println(crypto.newHash("md5").updateString("abc").digestHex());
    val mac = crypto.newHMAC("sha256", strings.toBytes("key"));
    mac.update(strings.toBytes("The quick brown fox jumps over the lazy dog"));
    println(mac.digestHex());
}
