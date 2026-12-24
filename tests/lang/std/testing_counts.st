package main;

use testing;

fn main() {
    testing.describe("math", fn() {
        testing.it("adds", fn() {
            testing.assertEqual(1 + 1, 2);
            testing.assertTrue(2 > 1);
        });
        testing.it("fails", fn() {
            testing.assertEqual(1, 2);
        });
    });
    println(testing.getPassedCount());
    println(testing.getFailedCount());
}
