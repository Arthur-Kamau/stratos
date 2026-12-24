package main;

use crypto;
use strings;

fn main() {
    val hash = crypto.hashPassword("s3cret");
    println(hash.startsWith("\$"));
    println(hash != crypto.hashPassword("s3cret"));
    println(crypto.verifyPassword("s3cret", hash));
    println(crypto.verifyPassword("wrong", hash));
    println(crypto.verifyPassword("s3cret", "not a hash"));

    // The self-describing PBKDF2 form is checked on every system
    val pbkdf2 = "\$pbkdf2-sha256\$i=1000\$c2FsdHNhbHRzYWx0c2FsdA==\$8nX7hwFEzIB8aPajJTYK8weHQc5Ngz0pFVAKvSu4jQA=";
    println(crypto.verifyPassword("password", pbkdf2));
    println(crypto.verifyPassword("Password", pbkdf2));

    val keys = crypto.generateRSAKeyPair(2048);
    println(strings.fromBytes(keys.publicKey).startsWith("-----BEGIN PUBLIC KEY-----"));
    println(strings.fromBytes(keys.privateKey).startsWith("-----BEGIN PRIVATE KEY-----"));
    val message = strings.toBytes("attack at dawn");
    val sealed = crypto.rsaEncrypt(message, keys.publicKey);
    println(sealed.length());
    println(strings.fromBytes(crypto.rsaDecrypt(sealed, keys.privateKey)));
    val signature = crypto.rsaSign(message, keys.privateKey);
    println(signature.length());
    println(crypto.rsaVerify(message, signature, keys.publicKey));
    println(crypto.rsaVerify(strings.toBytes("attack at dusk"), signature, keys.publicKey));
    try {
        crypto.rsaEncrypt(message, strings.toBytes("not a key"));
    } catch (e) {
        println("refused: not a key");
    }
}
