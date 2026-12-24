package main;

use template;

fn main() {
    val ctx = template.context();
    ctx.set("name", "World");
    ctx.setInt("n", 3);
    println(template.render("Hello, {{name}}! n={{n}}", ctx));
    println(template.escapeHtml("<a href=\"x\">&</a>"));
}
