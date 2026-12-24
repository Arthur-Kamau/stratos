---
title: collections
---

# Package: collections

## Dependencies

- math

## Functions

### `newList() List<T>`

*Native function*

**Source:** [std/collections/init.st:114](std/collections/init.st#L114)

---

### `listOf(items: Array<T>) List<T>`

*Native function*

**Source:** [std/collections/init.st:115](std/collections/init.st#L115)

---

### `newMap() Map<K,V>`

*Native function*

**Source:** [std/collections/init.st:118](std/collections/init.st#L118)

---

### `mapOf(entries: Array<Pair<K,V>>) Map<K,V>`

*Native function*

**Source:** [std/collections/init.st:119](std/collections/init.st#L119)

---

### `newSet() Set<T>`

*Native function*

**Source:** [std/collections/init.st:122](std/collections/init.st#L122)

---

### `setOf(items: Array<T>) Set<T>`

*Native function*

**Source:** [std/collections/init.st:123](std/collections/init.st#L123)

---

### `newQueue() Queue<T>`

*Native function*

**Source:** [std/collections/init.st:126](std/collections/init.st#L126)

---

### `newStack() Stack<T>`

*Native function*

**Source:** [std/collections/init.st:129](std/collections/init.st#L129)

---

### `range(start: int, end: int) List<int>`

**Source:** [std/collections/init.st:136](std/collections/init.st#L136)

---

### `generate(count: int, generator: Function<int,T>) List<T>`

**Source:** [std/collections/init.st:145](std/collections/init.st#L145)

---

### `zip(listA: List<A>, listB: List<B>) List<Pair<A,B>>`

**Source:** [std/collections/init.st:179](std/collections/init.st#L179)

---

### `take(list: List<T>, n: int) List<T>`

**Source:** [std/collections/init.st:224](std/collections/init.st#L224)

---

### `drop(list: List<T>, n: int) List<T>`

**Source:** [std/collections/init.st:236](std/collections/init.st#L236)

---

## Classes

### Class: `Set`

**Properties:**

- `items: Array<T>`

**Methods:**

#### `add(item: T) bool`

#### `remove(item: T) bool`

#### `contains(item: T) bool`

#### `clear() void`

#### `isEmpty() bool`

#### `length() int`

#### `union(other: Set<T>) Set<T>`

#### `intersection(other: Set<T>) Set<T>`

#### `difference(other: Set<T>) Set<T>`

#### `forEach(action: any) void`

#### `map(mapper: any) Set<R>`

#### `filter(predicate: any) Set<T>`

**Source:** [std/collections/init.st:14](std/collections/init.st#L14)

---

### Class: `List`

**Properties:**

- `items: Array<T>`

**Methods:**

#### `add(item: T) void`

#### `get(index: int) T`

#### `set(index: int, item: T) void`

#### `remove(index: int) T`

#### `clear() void`

#### `isEmpty() bool`

#### `length() int`

#### `map(mapper: any) List<R>`

#### `filter(predicate: any) List<T>`

#### `reduce(initial: R, accumulator: any) R`

#### `forEach(action: any) void`

#### `find(predicate: any) T?`

#### `any(predicate: any) bool`

#### `all(predicate: any) bool`

#### `sort(comparator: any) List<T>`

**Source:** [std/collections/init.st:33](std/collections/init.st#L33)

---

### Class: `Map`

**Methods:**

#### `put(key: K, value: V) void`

#### `get(key: K) V?`

#### `remove(key: K) bool`

#### `containsKey(key: K) bool`

#### `clear() void`

#### `isEmpty() bool`

#### `length() int`

#### `entries() List<Pair<K,V>>`

#### `forEach(action: any) void`

#### `map(mapper: any) Array<R>`

**Source:** [std/collections/init.st:59](std/collections/init.st#L59)

---

### Class: `Queue`

**Properties:**

- `items: Array<T>`

**Methods:**

#### `enqueue(item: T) void`

#### `dequeue() T?`

#### `peek() T?`

#### `isEmpty() bool`

#### `length() int`

#### `forEach(action: any) void`

**Source:** [std/collections/init.st:73](std/collections/init.st#L73)

---

### Class: `Stack`

**Properties:**

- `items: Array<T>`

**Methods:**

#### `push(item: T) void`

#### `pop() T?`

#### `peek() T?`

#### `isEmpty() bool`

#### `length() int`

#### `forEach(action: any) void`

**Source:** [std/collections/init.st:86](std/collections/init.st#L86)

---

### Class: `Pair`

**Properties:**

- `first: K`
- `second: V`

**Methods:**

#### `constructor(k: K, v: V) void`

**Source:** [std/collections/init.st:99](std/collections/init.st#L99)

---
