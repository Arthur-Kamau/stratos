---
title: async
---

# Package: async

## Functions

### `delay(ms: int) void`

*Native function*

**Source:** [std/async/init.st:38](std/async/init.st#L38)

---

### `sleep(ms: int) void`

*Native function*

**Source:** [std/async/init.st:39](std/async/init.st#L39)

---

### `spawn(action: Function) void`

*Native function*

**Source:** [std/async/init.st:40](std/async/init.st#L40)

---

### `run(action: Function) any`

*Native function*

**Source:** [std/async/init.st:44](std/async/init.st#L44)

---

### `all(tasks: any) any`

*Native function*

**Source:** [std/async/init.st:45](std/async/init.st#L45)

---

### `race(tasks: any) any`

*Native function*

**Source:** [std/async/init.st:46](std/async/init.st#L46)

---

### `timeout(task: any, ms: any) any`

*Native function*

**Source:** [std/async/init.st:47](std/async/init.st#L47)

---

### `sleepMs(ms: int) void`

**Source:** [std/async/init.st:59](std/async/init.st#L59)

---

### `delayValue(ms: int, value: T) Future<T>`

**Source:** [std/async/init.st:64](std/async/init.st#L64)

---

### `sequence2(task1: Function, task2: Function) Future<bool>`

**Source:** [std/async/init.st:70](std/async/init.st#L70)

---

### `sequence3(task1: Function, task2: Function, task3: Function) Future<bool>`

**Source:** [std/async/init.st:77](std/async/init.st#L77)

---

### `delayThen(delayMs: int, task: Function) Future<bool>`

**Source:** [std/async/init.st:85](std/async/init.st#L85)

---

### `measure(task: Function) Future<bool>`

**Source:** [std/async/init.st:92](std/async/init.st#L92)

---

### `doIf(condition: bool, task: Function) Future<bool>`

**Source:** [std/async/init.st:98](std/async/init.st#L98)

---

### `attempt(task: Function, fallback: Function) Future<bool>`

**Source:** [std/async/init.st:107](std/async/init.st#L107)

---

### `chain2(task1: Function, task2: Function) Future<R>`

**Source:** [std/async/init.st:113](std/async/init.st#L113)

---

### `repeatWithDelay(task: Function, count: int, delayMs: int) Future<int>`

**Source:** [std/async/init.st:120](std/async/init.st#L120)

---

### `retryWithBackoff(task: Function, maxAttempts: int, initialDelayMs: int) Future<bool>`

**Source:** [std/async/init.st:137](std/async/init.st#L137)

---

### `withMinDuration(task: Function, minMs: int) Future<bool>`

**Source:** [std/async/init.st:155](std/async/init.st#L155)

---

### `parallel2(task1: Function, task2: Function) Future<bool>`

**Source:** [std/async/init.st:162](std/async/init.st#L162)

---

### `parallel3(task1: Function, task2: Function, task3: Function) Future<bool>`

**Source:** [std/async/init.st:168](std/async/init.st#L168)

---

## Classes

### Class: `Future`

**Properties:**

- `state: PromiseState`
- `value: T?`
- `error: string?`

**Methods:**

#### `then(onFulfilled: Function) Future<R>`

#### `catch(onRejected: Function) Future<T>`

#### `await() T`

#### `isDone() bool`

**Source:** [std/async/init.st:16](std/async/init.st#L16)

---

### Class: `PromiseResult`

**Properties:**

- `status: string`
- `value: T?`
- `reason: string?`

**Source:** [std/async/init.st:27](std/async/init.st#L27)

---

## Enums

### Enum: `PromiseState`

**Variants:**

- `PENDING`
- `FULFILLED`
- `REJECTED`


---
