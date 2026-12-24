package main;

use collections;

// List, Set, Queue and Stack of std/collections are objects with methods
fn main() {
    val list = collections.listOf([3, 1, 2]);
    list.add(5);
    println(list.length());
    println(list.get(0));
    list.set(0, 4);
    println(list.remove(1));
    println(list.toArray());
    println(list.map(fn(x: int) int => x * 2).toArray());
    println(list.filter(fn(x: int) bool => x > 2).toArray());
    println(list.reduce(0, fn(sum: int, x: int) int => sum + x));
    println(list.sort(fn(a: int, b: int) int => a - b).toArray());
    println(list.find(fn(x: int) bool => x == 5));
    println(list.find(fn(x: int) bool => x == 99));
    println(list.any(fn(x: int) bool => x > 4));
    println(list.all(fn(x: int) bool => x > 4));
    println(list.contains(2));
    println(list.indexOf(5));

    // A list is shared, not copied, when it is passed on
    val same = list;
    same.clear();
    println(list.isEmpty());

    val empty = collections.newList<string>();
    empty.add("only");
    println(empty.first());

    val set = collections.setOf([1, 1, 2]);
    println(set.length());
    println(set.add(2));
    println(set.add(3));
    println(set.contains(3));
    println(set.remove(1));
    println(set.remove(1));
    val other = collections.setOf([3, 4]);
    println(set.union(other).toArray());
    println(set.intersection(other).toArray());
    println(set.difference(other).toArray());
    println(set.map(fn(x: int) int => x % 2).toArray());
    println(set.filter(fn(x: int) bool => x > 2).toArray());

    val queue = collections.newQueue<string>();
    queue.enqueue("first");
    queue.enqueue("second");
    println(queue.peek());
    println(queue.dequeue());
    println(queue.length());
    queue.forEach(fn(item: string) { println("queued ${item}"); });
    queue.dequeue();
    println(queue.dequeue());
    println(queue.isEmpty());

    val stack = collections.newStack<int>();
    stack.push(1);
    stack.push(2);
    println(stack.peek());
    println(stack.pop());
    println(stack.pop());
    println(stack.pop());
    println(stack.isEmpty());

    val map = collections.newMap<string, int>();
    map.put("a", 1);
    map.put("b", 2);
    println(map.get("a"));
    println(map.containsKey("b"));
    println(map.remove("a"));
    println(map.length());
    map.forEach(fn(key: string, value: int) { println("${key}=${value}"); });

    println(collections.range(0, 4).toArray());
    println(collections.take(collections.listOf([1, 2, 3]), 2).toArray());
    println(collections.drop(collections.listOf([1, 2, 3]), 2).toArray());
    val pairs = collections.zip(collections.listOf([1, 2]), collections.listOf(["x", "y"]));
    println(pairs.get(1).second);
}
