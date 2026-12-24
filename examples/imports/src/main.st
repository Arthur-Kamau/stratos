package main;

use util;
use model;

// import util package
// imports everything
// files in src belong to main package
fn main() {
    // use class Util from the util package
    val u = Util();
    u.hello();

    // and UserModel from the model package
    val user = model.UserModel("Ada", 36, "London");
    println(user.describe());
}
