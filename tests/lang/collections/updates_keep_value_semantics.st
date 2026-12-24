// Arrays and maps are values. Updating one through its variable (push, xs[i] = v,
// m[k] = v) changes that variable only: not a copy made earlier, not the caller's array.
package main;

class Bag {
    pub var items: array<int> = [];
    pub fn put(x: int) void { this.items.push(x); }
}

fn grow(xs: array<int>) int {
    xs.push(99);
    xs[0] = -1;
    return xs.length();
}

fn next(counter: array<int>) int {
    return counter.length() * 10;
}

fn main() {
    var a: array<int> = [1, 2, 3];
    val b = a;
    a.push(4);
    a[0] = 10;
    println(a);
    println(b);
    println(grow(a));
    println(a);

    // The value pushed may mention the array itself, and so may the index
    a.push(a.length());
    a.push(next(a));
    a[a.length() - 1] = 7;
    println(a);
    println(a.isEmpty());

    var names: array<string> = [];
    names.push("x");
    names.push("y" + "z");
    println(names);
    var ratios: array<float> = [0.5];
    ratios.push(1.5);
    ratios.push(2);
    println(ratios);

    var m: map<string, int> = {"a": 1};
    val copy = m;
    val key = "b";
    m[key] = 2;
    m["a"] = m["a"] + 5;
    m["k${m.size()}"] = 3;
    println(m["a"]);
    println(m["b"]);
    println(m["k2"]);
    println(copy.size());
    println(m.size());

    val bag = Bag();
    bag.put(1);
    bag.put(2);
    println(bag.items);

    val seen: array<int> = [];
    val add = fn(x: int) { seen.push(x); };
    add(5);
    println(seen.length());

    var maybe: array<int>? = Some([1, 2]);
    if maybe != None {
        println(maybe.length());
        println(maybe[1]);
    }
}
