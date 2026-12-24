---
title: concurrent
---

# Package: concurrent

## Dependencies

- time

## Functions

### `go(action: Function) void`

*Native function*

**Source:** [std/concurrent/init.st:85](std/concurrent/init.st#L85)

---

### `goWithArgs(action: Function, args: Array<any>) void`

*Native function*

**Source:** [std/concurrent/init.st:86](std/concurrent/init.st#L86)

---

### `newChannel(capacity: int) Channel<T>`

*Native function*

**Source:** [std/concurrent/init.st:89](std/concurrent/init.st#L89)

---

### `newBufferedChannel(capacity: int) Channel<T>`

*Native function*

**Source:** [std/concurrent/init.st:90](std/concurrent/init.st#L90)

---

### `select(cases: Array<SelectCase>) int`

*Native function*

::: warning Not implemented yet
`concurrent.select` is declared but has no implementation. Calling it is a compile error.
:::

**Source:** [std/concurrent/init.st:93](std/concurrent/init.st#L93)

---

### `newMutex() Mutex`

*Native function*

**Source:** [std/concurrent/init.st:103](std/concurrent/init.st#L103)

---

### `newRWMutex() RWMutex`

*Native function*

**Source:** [std/concurrent/init.st:104](std/concurrent/init.st#L104)

---

### `newWaitGroup() WaitGroup`

*Native function*

**Source:** [std/concurrent/init.st:107](std/concurrent/init.st#L107)

---

### `newOnce() Once`

*Native function*

**Source:** [std/concurrent/init.st:108](std/concurrent/init.st#L108)

---

### `newSemaphore(capacity: int) Semaphore`

*Native function*

**Source:** [std/concurrent/init.st:109](std/concurrent/init.st#L109)

---

### `getThreadId() int`

*Native function*

**Source:** [std/concurrent/init.st:112](std/concurrent/init.st#L112)

---

### `getThreadCount() int`

*Native function*

**Source:** [std/concurrent/init.st:113](std/concurrent/init.st#L113)

---

### `setMaxThreads(count: int) void`

*Native function*

::: warning Not implemented yet
`concurrent.setMaxThreads` is declared but has no implementation. Calling it is a compile error.
:::

**Source:** [std/concurrent/init.st:114](std/concurrent/init.st#L114)

---

### `atomicAdd(ptr: int*, value: int) int`

*Native function*

::: warning Not implemented yet
`concurrent.atomicAdd` is declared but has no implementation. Calling it is a compile error.
:::

**Source:** [std/concurrent/init.st:117](std/concurrent/init.st#L117)

---

### `atomicCompareAndSwap(ptr: int*, old: int, new: int) bool`

*Native function*

::: warning Not implemented yet
`concurrent.atomicCompareAndSwap` is declared but has no implementation. Calling it is a compile error.
:::

**Source:** [std/concurrent/init.st:118](std/concurrent/init.st#L118)

---

### `atomicLoad(ptr: int*) int`

*Native function*

::: warning Not implemented yet
`concurrent.atomicLoad` is declared but has no implementation. Calling it is a compile error.
:::

**Source:** [std/concurrent/init.st:119](std/concurrent/init.st#L119)

---

### `atomicStore(ptr: int*, value: int) void`

*Native function*

::: warning Not implemented yet
`concurrent.atomicStore` is declared but has no implementation. Calling it is a compile error.
:::

**Source:** [std/concurrent/init.st:120](std/concurrent/init.st#L120)

---

### `spawn(task: Function<Result<T,Error>>) Future<T>`

**Source:** [std/concurrent/init.st:128](std/concurrent/init.st#L128)

---

### `parallelMap(items: Array<T>, mapper: Function<T,R>) Array<R>`

**Source:** [std/concurrent/init.st:146](std/concurrent/init.st#L146)

---

### `pipeline(input: Channel<T>, stages: Array<Function<T,T>>) Channel<T>`

**Source:** [std/concurrent/init.st:169](std/concurrent/init.st#L169)

---

### `fanIn(channels: Array<Channel<T>>) Channel<T>`

**Source:** [std/concurrent/init.st:199](std/concurrent/init.st#L199)

---

### `newWorkerPool(workers: int, workerFn: Function<T,R>) WorkerPool<T,R>`

**Source:** [std/concurrent/init.st:267](std/concurrent/init.st#L267)

---

### `newRateLimiter(requestsPerSecond: int) RateLimiter`

**Source:** [std/concurrent/init.st:298](std/concurrent/init.st#L298)

---

### `withTimeout(task: Function<Result<T,Error>>, timeout: Duration) Result<T,Error>`

**Source:** [std/concurrent/init.st:303](std/concurrent/init.st#L303)

---

### `retryParallel(task: Function<Result<T,Error>>, attempts: int) Result<T,Error>`

**Source:** [std/concurrent/init.st:344](std/concurrent/init.st#L344)

---

## Classes

### Class: `Channel`

**Properties:**

- `buffer: Array<T>`
- `capacity: int`
- `closed: bool`

**Methods:**

#### `send(value: T) bool`

#### `receive() T?`

#### `tryReceive() Pair<T?,bool>`

#### `close() void`

#### `isClosed() bool`

**Source:** [std/concurrent/init.st:12](std/concurrent/init.st#L12)

---

### Class: `Mutex`

**Properties:**

- `locked: bool`
- `owner: int`

**Methods:**

#### `lock() void`

#### `unlock() void`

#### `tryLock() bool`

**Source:** [std/concurrent/init.st:24](std/concurrent/init.st#L24)

---

### Class: `RWMutex`

**Properties:**

- `readers: int`
- `writer: bool`

**Methods:**

#### `rLock() void`

#### `rUnlock() void`

#### `lock() void`

#### `unlock() void`

**Source:** [std/concurrent/init.st:33](std/concurrent/init.st#L33)

---

### Class: `WaitGroup`

**Properties:**

- `count: int`
- `mutex: Mutex`

**Methods:**

#### `add(delta: int) void`

#### `done() void`

#### `wait() void`

**Source:** [std/concurrent/init.st:43](std/concurrent/init.st#L43)

---

### Class: `Once`

**Properties:**

- `done: bool`
- `mutex: Mutex`

**Methods:**

#### `do(action: Function) void`

**Source:** [std/concurrent/init.st:52](std/concurrent/init.st#L52)

---

### Class: `Semaphore`

**Properties:**

- `count: int`
- `capacity: int`
- `mutex: Mutex`

**Methods:**

#### `acquire() void`

#### `release() void`

#### `tryAcquire() bool`

**Source:** [std/concurrent/init.st:59](std/concurrent/init.st#L59)

---

### Class: `Future`

**Properties:**

- `result: Optional<Result<T,Error>>`
- `done: bool`
- `channel: Channel<Result<T,Error>>`

**Methods:**

#### `get() Result<T,Error>`

#### `getWithTimeout(timeout: Duration) Result<T,Error>`

#### `isDone() bool`

#### `cancel() void`

**Source:** [std/concurrent/init.st:69](std/concurrent/init.st#L69)

---

### Class: `SelectCase`

**Properties:**

- `channel: Channel<any>`
- `send: bool`
- `value: Optional<any>`
- `handler: Function`

**Source:** [std/concurrent/init.st:95](std/concurrent/init.st#L95)

---

### Class: `WorkerPool`

**Properties:**

- `workers: int`
- `jobs: Channel<T>`
- `results: Channel<R>`
- `wg: WaitGroup`

**Methods:**

#### `constructor(numWorkers: int, workerFn: Function<T,R>) void`

#### `submit(job: T) void`

#### `close() void`

**Source:** [std/concurrent/init.st:227](std/concurrent/init.st#L227)

---

### Class: `RateLimiter`

**Properties:**

- `tokens: Semaphore`
- `rate: Duration`

**Methods:**

#### `constructor(requestsPerSecond: int) void`

#### `acquire() void`

#### `tryAcquire() bool`

**Source:** [std/concurrent/init.st:272](std/concurrent/init.st#L272)

---
