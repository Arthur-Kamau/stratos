// Doc comments (`///` lines and `/** */`) may stand in front of anything, also inside
// classes and bodies, and change nothing
package main;

/// A counter.
/// @param start where it starts
class Counter {
    /// The count.
    pub var count: int;

    /** Makes one. */
    constructor(start: int) {
        /// Not a declaration: ignored
        this.count = start;
    }

    /// Adds to the count.
    /// @param by how much
    /// @returns the new count
    pub fn add(by: int) int {
        this.count = this.count + by;
        /** Also ignored */
        return this.count;
    }
}

/// Doubles.
fn twice(x: int) int => x * 2;

//// Four slashes: an ordinary comment
fn main() {
    val c = Counter(1);
    /// before a statement
    println(c.add(2));
    println(twice(c.count)); /// at the end of a line
}
