// A module for the cases in tests/lang/sema: not a case itself.
package fixture_lib;

// Declared without a body, and nothing provides it
fn missing(x: int) int;

fn wrapper(x: int) int {
    return missing(x) + 1;
}

fn fine(x: int) int {
    return hidden() + x;
}

private fn hidden() int {
    return 41;
}
