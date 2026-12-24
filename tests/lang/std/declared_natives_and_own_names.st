// Natives that std did not declare (strings.join, regex.matches, math.log ...) can be
// imported by name, and a function of the program wins over a std function of its name
package main;
use strings.{join, padLeft};
use regex;
use math;
use concurrent;

fn count(xs: array<int>) int { return xs.length(); }

fn main() {
    println(join(["a", "b"], "-"));
    println(padLeft("7", 3, "0"));
    println(strings.reverse("abc"));
    println(regex.matches("[a-z]+", "abc"));
    println(regex.replaceAll("[0-9]", "a1b2", "#"));
    println(math.log(1.0));
    println(math.PHI > 1.6);
    println(count([1, 2]));
    concurrent.sleep(1);
    println(regex.isEmail("a@b.co"));
}
