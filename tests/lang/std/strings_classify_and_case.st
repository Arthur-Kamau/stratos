package main;

use strings;

fn main() {
    println(strings.isDigit("123"));
    println(strings.isDigit("12a"));
    println(strings.isAlpha("abc"));
    println(strings.isAlpha("ab1"));
    println(strings.isAlphaNumeric("a1"));
    println(strings.capitalize("hello"));
    println(strings.uncapitalize("Hello"));
    println(strings.toCamelCase("hello world"));
    println(strings.toPascalCase("hello world"));
    println(strings.toSnakeCase("Hello World"));
    println(strings.toKebabCase("Hello World"));
}
