// `override` and `pub` may come in either order
package main;
class A { pub fn f() int => 1; }
class B : A { override pub fn f() int => 2; }
class C : A { pub override fn f() int => 3; }
fn main() { println(B().f() + C().f()); }
