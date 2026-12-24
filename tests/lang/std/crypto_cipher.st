package main;

use crypto;
use strings;

fn main() {
    val key = strings.toBytes("0123456789abcdef0123456789abcdef");
    val iv = strings.toBytes("0123456789abcdef");
    val cipher = crypto.newCipher("aes-256-cbc", key, iv);

    val sealed = cipher.encrypt(strings.toBytes("sixteen byte msg"));
    println(sealed.length());
    println(strings.fromBytes(cipher.decrypt(sealed)));

    val text = cipher.encryptString("hello, cipher");
    println(text);
    println(cipher.decryptString(text));

    // A stream mode keeps the length
    val ctr = crypto.newCipher("aes-128-ctr", strings.toBytes("0123456789abcdef"), iv);
    println(ctr.encrypt(strings.toBytes("abc")).length());
    println(strings.fromBytes(ctr.decrypt(ctr.encrypt(strings.toBytes("abc")))));

    try {
        crypto.newCipher("aes-256-cbc", strings.toBytes("short"), iv);
    } catch (e) {
        println("refused: wrong key length");
    }
    try {
        crypto.newCipher("rot13", key, iv);
    } catch (e) {
        println("refused: unknown algorithm");
    }
}
