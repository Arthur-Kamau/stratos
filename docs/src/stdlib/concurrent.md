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

**Source:** [std/concurrent/init.st:96](std/concurrent/init.st#L96)

---

### `recvCase(channel: any, handler: Function) SelectCase`

**Source:** [std/concurrent/init.st:105](std/concurrent/init.st#L105)

---

### `sendCase(channel: any, value: any, handler: Function) SelectCase`

**Source:** [std/concurrent/init.st:109](std/concurrent/init.st#L109)

---

### `newMutex() Mutex`

*Native function*

**Source:** [std/concurrent/init.st:114](std/concurrent/init.st#L114)

---

### `newRWMutex() RWMutex`

*Native function*

**Source:** [std/concurrent/init.st:115](std/concurrent/init.st#L115)

---

### `newWaitGroup() WaitGroup`

*Native function*

**Source:** [std/concurrent/init.st:118](std/concurrent/init.st#L118)

---

### `newOnce() Once`

*Native function*

**Source:** [std/concurrent/init.st:119](std/concurrent/init.st#L119)

---

### `newSemaphore(capacity: int) Semaphore`

*Native function*

**Source:** [std/concurrent/init.st:120](std/concurrent/init.st#L120)

---

### `getThreadId() int`

*Native function*

**Source:** [std/concurrent/init.st:123](std/concurrent/init.st#L123)

---

### `getThreadCount() int`

*Native function*

**Source:** [std/concurrent/init.st:124](std/concurrent/init.st#L124)

---

### `newAtomicInt(initial: int) AtomicInt`

*Native function*

**Source:** [std/concurrent/init.st:135](std/concurrent/init.st#L135)

---

### `spawn(task: Function<Result<T,Error>>) Future<T>`

**Source:** [std/concurrent/init.st:143](std/concurrent/init.st#L143)

---

### `parallelMap(items: Array<T>, mapper: Function<T,R>) Array<R>`

**Source:** [std/concurrent/init.st:164](std/concurrent/init.st#L164)

---

### `pipeline(input: Channel<T>, stages: Array<Function<T,T>>) Channel<T>`

**Source:** [std/concurrent/init.st:187](std/concurrent/init.st#L187)

---

### `fanIn(channels: Array<Channel<T>>) Channel<T>`

**Source:** [std/concurrent/init.st:217](std/concurrent/init.st#L217)

---

### `newWorkerPool(workers: int, workerFn: Function<T,R>) WorkerPool<T,R>`

**Source:** [std/concurrent/init.st:285](std/concurrent/init.st#L285)

---

### `newRateLimiter(requestsPerSecond: int) RateLimiter`

**Source:** [std/concurrent/init.st:316](std/concurrent/init.st#L316)

---

### `withTimeout(task: Function<Result<T,Error>>, timeout: Duration) Result<T,Error>`

**Source:** [std/concurrent/init.st:321](std/concurrent/init.st#L321)

---

### `retryParallel(task: Function<Result<T,Error>>, attempts: int) Result<T,Error>`

**Source:** [std/concurrent/init.st:334](std/concurrent/init.st#L334)

---

### `sleep(ms: int) void`

*Native function*

**Source:** [std/concurrent/init.st:359](std/concurrent/init.st#L359)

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

**Source:** [std/concurrent/init.st:98](std/concurrent/init.st#L98)

---

### Class: `AtomicInt`

**Methods:**

#### `load() int`

#### `store(value: int) void`

#### `add(delta: int) int`

#### `compareAndSwap(expected: int, value: int) bool`

**Source:** [std/concurrent/init.st:128](std/concurrent/init.st#L128)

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

**Source:** [std/concurrent/init.st:245](std/concurrent/init.st#L245)

---

### Class: `RateLimiter`

**Properties:**

- `tokens: Semaphore`
- `rate: Duration`

**Methods:**

#### `constructor(requestsPerSecond: int) void`

#### `acquire() void`

#### `tryAcquire() bool`

**Source:** [std/concurrent/init.st:290](std/concurrent/init.st#L290)

---
