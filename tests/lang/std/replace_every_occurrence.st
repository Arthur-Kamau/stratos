package main;

use strings;
use xml;
use template;

fn main() {
    println("a-b-c".replace("-", "+"));
    println("a-b-c".replaceAll("-", "+"));
    println("a-b-c".replaceFirst("-", "+"));
    println(strings.replace("aaa", "a", "aa"));
    println(strings.replaceFirst("x.y.z", ".", "/"));
    println("abc".replace("", "!"));
    println(xml.escapeText("<script>alert('xss')</script> & <b>"));
    println(xml.escapeAttr("\"a\" 'b' \"c\" <>&&"));
    println(template.escapeHtml("<i>1</i> & <i>2</i> \"q\" 'r'"));
}
