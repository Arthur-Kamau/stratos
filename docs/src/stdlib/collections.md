---
title: collections
---

# Package: collections

## Dependencies

- math

## Functions

### `newList() List<T>`

*Native function*

**Source:** [std/collections/init.st:122](std/collections/init.st#L122)

---

### `listOf(items: Array<T>) List<T>`

*Native function*

**Source:** [std/collections/init.st:123](std/collections/init.st#L123)

---

### `newMap() Map<K,V>`

*Native function*

**Source:** [std/collections/init.st:126](std/collections/init.st#L126)

---

### `mapOf(entries: Array<Pair<K,V>>) Map<K,V>`

*Native function*

**Source:** [std/collections/init.st:127](std/collections/init.st#L127)

---

### `newSet() Set<T>`

*Native function*

**Source:** [std/collections/init.st:130](std/collections/init.st#L130)

---

### `setOf(items: Array<T>) Set<T>`

*Native function*

::: warning Not implemented yet
`collections.setOf` is declared but has no implementation. Calling it is a compile error.
:::

**Source:** [std/collections/init.st:131](std/collections/init.st#L131)

---

### `newQueue() Queue<T>`

*Native function*

::: warning Not implemented yet
`collections.newQueue` is declared but has no implementation. Calling it is a compile error.
:::

**Source:** [std/collections/init.st:134](std/collections/init.st#L134)

---

### `newStack() Stack<T>`

*Native function*

::: warning Not implemented yet
`collections.newStack` is declared but has no implementation. Calling it is a compile error.
:::

**Source:** [std/collections/init.st:137](std/collections/init.st#L137)

---

### `range(start: int, end: int) List<int>`

**Source:** [std/collections/init.st:144](std/collections/init.st#L144)

---

### `generate(count: int, generator: Function<int,T>) List<T>`

**Source:** [std/collections/init.st:153](std/collections/init.st#L153)

---

### `zip(listA: List<A>, listB: List<B>) List<Pair<A,B>>`

**Source:** [std/collections/init.st:187](std/collections/init.st#L187)

---

### `take(list: List<T>, n: int) List<T>`

**Source:** [std/collections/init.st:232](std/collections/init.st#L232)

---

### `drop(list: List<T>, n: int) List<T>`

**Source:** [std/collections/init.st:244](std/collections/init.st#L244)

---

## Classes

### Class: `Set`

**Properties:**

- `items: Array<T>`
- `size: int`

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

**Source:** [std/collections/init.st:12](std/collections/init.st#L12)

---

### Class: `List`

**Properties:**

- `items: Array<T>`
- `size: int`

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

**Source:** [std/collections/init.st:32](std/collections/init.st#L32)

---

### Class: `Map`

**Properties:**

- `keys: Array<K>`
- `values: Array<V>`
- `size: int`

**Methods:**

#### `put(key: K, value: V) void`

#### `get(key: K) V?`

#### `remove(key: K) V?`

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
- `front: int`
- `rear: int`
- `size: int`

**Methods:**

#### `enqueue(item: T) void`

#### `dequeue() T?`

#### `peek() T?`

#### `isEmpty() bool`

#### `length() int`

#### `forEach(action: any) void`

**Source:** [std/collections/init.st:77](std/collections/init.st#L77)

---

### Class: `Stack`

**Properties:**

- `items: Array<T>`
- `top: int`

**Methods:**

#### `push(item: T) void`

#### `pop() T?`

#### `peek() T?`

#### `isEmpty() bool`

#### `length() int`

#### `forEach(action: any) void`

**Source:** [std/collections/init.st:93](std/collections/init.st#L93)

---

### Class: `Pair`

**Properties:**

- `first: K`
- `second: V`

**Methods:**

#### `constructor(k: K, v: V) void`

**Source:** [std/collections/init.st:107](std/collections/init.st#L107)

---
