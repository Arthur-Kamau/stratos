---
title: Concurrency
description: Goroutines, channels, mutexes, and concurrent programming in Stratos
---

# Concurrency

Stratos provides powerful concurrency primitives inspired by Go, including lightweight goroutines, typed channels, and synchronization primitives.

::: warning Runtime stability
Goroutines, channels, `WaitGroup`, `Mutex` and `select` work, but the interpreter is not yet fully safe when several goroutines run interpreter code at the same moment. The examples on this page are written in the forms that proved most reliable, but a program with several goroutines can still crash on rare runs. Other forms (anonymous `go fn() { ... }` goroutines that call methods on a shared object, or a reader and a writer on the same channel at the same time) hang or crash more often. The warnings below describe the known cases.
:::

## Goroutines

Goroutines are lightweight threads managed by the Stratos runtime. They're ideal for concurrent tasks that don't need the overhead of OS threads.

### Launching Goroutines

```stratos
package main;

use concurrent;

fn main() {
    // Launch a goroutine with concurrent.go()
    concurrent.go(() => {
        println("Hello from goroutine!");
    });

    // Main continues immediately
    println("Main function");

    // Wait for goroutine to complete
    concurrent.sleep(100);
}
```

### Goroutines with Parameters

Start a named function as a goroutine with the `go` statement:

```stratos
package main;

use concurrent;

fn worker(id: int, wg: WaitGroup) {
    println("Worker " + id + " starting");
    println("Worker " + id + " done");
    wg.done();
}

fn main() {
    val wg = concurrent.newWaitGroup();
    wg.add(3);

    // Launch multiple workers
    go worker(1, wg);
    go worker(2, wg);
    go worker(3, wg);

    // Wait for all workers
    wg.wait();
    println("All workers completed");
}
```

::: warning Goroutines and loop variables
A goroutine started inside a `for` loop cannot reliably read the loop variable: `go worker(i, wg)` and `concurrent.go(() => worker(i))` evaluate `i` after the loop has moved on and fail with `Error in goroutine: Undefined variable: i`. Start goroutines with literal arguments as above, or hand each one its input through a channel (see [WaitGroup](#waitgroup)).
:::

::: tip Goroutine Characteristics
- Extremely lightweight (small stack, grows as needed)
- Multiplexed onto OS threads by the runtime
- Communication via channels (recommended) or shared memory with synchronization
:::

## Channels

Channels are typed conduits for communication between goroutines. They ensure safe data transfer without explicit locking.

### Creating Channels

```stratos
package main;

use concurrent;

fn main() {
    // Unbuffered channel
    val unbuffered = Channel<int>();

    // Buffered channel (capacity of 5)
    val buffered = Channel<int>(5);

    // The same, through the module function
    val alsoBuffered = concurrent.newChannel<int>(5);
}
```

### Sending and Receiving

```stratos
package main;

use concurrent;

fn main() {
    val ch = concurrent.newChannel<int>(1);

    // Send a value
    ch.send(42);

    // Receive a value
    val value = ch.receive();
    println("Received: " + value);
}
```

### Channel Communication Pattern

```stratos
package main;

use concurrent;

fn producer(ch: Channel<int>) {
    for val i in 1..=5 {
        println("Sending: " + i);
        ch.send(i);
    }
    ch.send(-1);  // Sentinel: no more values
}

fn main() {
    val ch = Channel<int>(2);

    go producer(ch);

    while true {
        val value = ch.receive();
        if (value < 0) {
            break;  // Producer is finished
        }
        println("Received: " + value);
    }
}
```

::: warning Detecting the end of a channel
`ch.close()` and `ch.isClosed()` work, but a `receive()` on a closed, empty channel returns a value that cannot be compared or printed (`value == null` does not work). Signal the end of the data with a sentinel value, as above, or agree on the number of values in advance.
:::

::: warning Receiving while another goroutine is sending
A `receive()` that runs at the same moment as a `send()` on the same channel occasionally returns an empty value instead of waiting, which then fails with `cannot compare void with int`. The larger examples on this page avoid this by waiting for the senders with a `WaitGroup` before reading the results from a buffered channel.
:::

::: warning Arrow operators
The Go-style operators `ch <- value` and `<-ch` do not parse. Use `ch.send(value)` and `ch.receive()`. The arrow form is only valid inside a `select` case.
:::

## WaitGroup

WaitGroup waits for a collection of goroutines to finish. Here each worker receives its id through a channel:

```stratos
package main;

use concurrent;

fn worker(ids: Channel<int>, wg: WaitGroup) {
    val id = ids.receive();
    println("Worker " + id + " starting");
    concurrent.sleep(100);
    println("Worker " + id + " done");
    wg.done();
}

fn main() {
    val wg = concurrent.newWaitGroup();
    val ids = Channel<int>(5);

    for val i in 1..=5 {
        ids.send(i);
    }

    wg.add(5);
    go worker(ids, wg);
    go worker(ids, wg);
    go worker(ids, wg);
    go worker(ids, wg);
    go worker(ids, wg);

    wg.wait();  // Block until all workers done
    println("All workers completed");
}
```

### WaitGroup Pattern with Defer

```stratos
package main;

use concurrent;

fn worker(id: int, wg: WaitGroup) {
    defer wg.done();  // Ensure done() is called even on error

    println("Worker " + id + " processing");
    // Do work...
}

fn main() {
    val wg = concurrent.newWaitGroup();
    wg.add(3);

    go worker(1, wg);
    go worker(2, wg);
    go worker(3, wg);

    wg.wait();
    println("Complete");
}
```

## Mutex

Mutex provides mutual exclusion for protecting shared state.

### Basic Mutex Usage

```stratos
package main;

use concurrent;

class Tally {
    pub var count: int;

    constructor() {
        this.count = 0;
    }
}

fn increment(mutex: Mutex, tally: Tally, wg: WaitGroup) {
    mutex.lock();
    tally.count += 1;
    mutex.unlock();
    wg.done();
}

fn main() {
    val mutex = concurrent.newMutex();
    val wg = concurrent.newWaitGroup();
    val tally = Tally();

    // Launch concurrent incrementers
    wg.add(3);
    go increment(mutex, tally, wg);
    go increment(mutex, tally, wg);
    go increment(mutex, tally, wg);

    wg.wait();
    println("Counter: " + tally.count);  // Counter: 3
}
```

### Mutex with Defer

```stratos
package main;

use concurrent;

class SharedData {
    pub var value: int;

    constructor() {
        this.value = 0;
    }
}

fn safeUpdate(mutex: Mutex, data: SharedData) {
    mutex.lock();
    defer mutex.unlock();  // Always releases lock

    // Safe to modify data here
    data.value = data.value + 1;
}

fn main() {
    val mutex = concurrent.newMutex();
    val data = SharedData();

    safeUpdate(mutex, data);
    safeUpdate(mutex, data);
    println(data.value);  // 2
}
```

::: warning Mutex Best Practices
- Always unlock in a defer statement to prevent deadlocks
- Keep critical sections as short as possible
- Prefer channels for communication when possible
:::

## Worker Pool Pattern

A common pattern for processing work concurrently. Each worker stops when it receives the sentinel `-1`:

```stratos
package main;

use concurrent;

fn worker(jobs: Channel<int>, results: Channel<int>, wg: WaitGroup) {
    defer wg.done();

    while true {
        val job = jobs.receive();
        if (job < 0) {
            break;  // No more jobs
        }
        results.send(job * 2);
    }
}

fn main() {
    val numJobs = 6;

    val jobs = Channel<int>(10);
    val results = Channel<int>(10);

    // Queue the jobs, then one sentinel per worker
    for val j in 1..=numJobs {
        jobs.send(j);
    }
    jobs.send(-1);
    jobs.send(-1);
    jobs.send(-1);

    // Start workers and wait for them to drain the queue
    val wg = concurrent.newWaitGroup();
    wg.add(3);
    go worker(jobs, results, wg);
    go worker(jobs, results, wg);
    go worker(jobs, results, wg);
    wg.wait();

    // Collect results
    var total = 0;
    var received = 0;
    while (received < numJobs) {
        total += results.receive();
        received++;
    }
    println("Total: " + total);  // Total: 42
}
```

## Pipeline Pattern

Chain stages of processing using channels:

```stratos
package main;

use concurrent;

fn generate(out: Channel<int>, wg: WaitGroup) {
    defer wg.done();

    for val i in 1..=5 {
        out.send(i);
    }
    out.send(-1);
}

fn square(input: Channel<int>, output: Channel<int>, wg: WaitGroup) {
    defer wg.done();

    while true {
        val n = input.receive();
        if (n < 0) {
            break;
        }
        output.send(n * n);
    }
    output.send(-1);
}

fn main() {
    val naturals = Channel<int>(10);
    val squares = Channel<int>(10);

    // Run each stage and wait for it before starting the next
    val stage1 = concurrent.newWaitGroup();
    stage1.add(1);
    go generate(naturals, stage1);
    stage1.wait();

    val stage2 = concurrent.newWaitGroup();
    stage2.add(1);
    go square(naturals, squares, stage2);
    stage2.wait();

    while true {
        val n = squares.receive();
        if (n < 0) {
            break;
        }
        println("Value: " + n);
    }
}
```

Output:
```
Value: 1
Value: 4
Value: 9
Value: 16
Value: 25
```

## Select Statement

Select picks the first case whose channel has a value ready. The `else` branch runs when no channel is ready:

```stratos
package main;

use concurrent;

fn main() {
    val ch1 = Channel<int>(1);
    val ch2 = Channel<string>(1);

    select {
        case v <- ch1:
            println("Received int: " + v);
        else:
            println("No channel ready");
    }

    ch2.send("hello");

    select {
        case v <- ch1:
            println("Received int: " + v);
        case s <- ch2:
            println("Received string: " + s);
    }
}
```

Output:
```
No channel ready
Received string: hello
```

::: warning Select with a timeout
`time.after(ms)` is declared but not implemented, so `select` cannot wait with a timeout yet. Use an `else` branch to avoid blocking.
:::

## Thread Utilities

```stratos
package main;

use concurrent;

fn main() {
    // Get current thread ID
    val threadId = concurrent.getThreadId();
    println(threadId > 0);  // true

    // Sleep for milliseconds
    concurrent.sleep(100);
}
```

## Concurrent Data Structures

### Thread-Safe Counter

```stratos
package main;

use concurrent;

class SafeCounter {
    private var count: int;
    private var mutex: Mutex;

    constructor() {
        this.count = 0;
        this.mutex = concurrent.newMutex();
    }

    pub fn increment() {
        this.mutex.lock();
        defer this.mutex.unlock();
        this.count = this.count + 1;
    }

    pub fn get() int {
        this.mutex.lock();
        defer this.mutex.unlock();
        return this.count;
    }
}

fn bump(counter: SafeCounter, wg: WaitGroup) {
    counter.increment();
    wg.done();
}

fn main() {
    val counter = SafeCounter();
    val wg = concurrent.newWaitGroup();

    wg.add(3);
    go bump(counter, wg);
    go bump(counter, wg);
    go bump(counter, wg);

    wg.wait();
    println(counter.get());  // 3
}
```

### Thread-Safe Map

```stratos
package main;

use concurrent;

class SafeMap {
    private var data: map<string, int>;
    private var mutex: Mutex;

    constructor() {
        this.data = {"": 0};
        this.mutex = concurrent.newMutex();
    }

    pub fn put(key: string, value: int) {
        this.mutex.lock();
        defer this.mutex.unlock();
        this.data[key] = value;
    }

    pub fn get(key: string) int {
        this.mutex.lock();
        defer this.mutex.unlock();
        return this.data[key];
    }
}

fn main() {
    val scores = SafeMap();
    scores.put("alice", 90);
    scores.put("bob", 85);
    println(scores.get("alice"));  // 90
}
```

## Best Practices

::: tip Prefer Channels Over Shared Memory
"Don't communicate by sharing memory; share memory by communicating."
Channels make data flow explicit and prevent race conditions.
:::

::: tip Keep Critical Sections Small
When using mutexes, minimize the code between lock and unlock.
This reduces contention and improves performance.
:::

::: tip Always Release Locks
Use `defer mutex.unlock()` immediately after locking to ensure locks are always released, even on errors or early returns.
:::

::: warning Avoid Deadlocks
- Always acquire locks in a consistent order
- Use timeouts when possible
- Consider using channels instead of multiple locks
:::

::: tip Size Buffered Channels Appropriately
- Unbuffered: Synchronous, blocking communication
- Buffered: Decouples sender and receiver timing
- Too large: Memory waste
- Too small: Potential bottlenecks
:::

## Complete Example: Parallel Word Counter

```stratos
package main;

use concurrent;
use strings;

fn counter(lines: Channel<string>, counts: Channel<int>, wg: WaitGroup) {
    defer wg.done();

    while true {
        val line = lines.receive();
        if (line == "") {
            break;  // Empty line is the sentinel
        }
        counts.send(strings.wordCount(line));
    }
}

fn main() {
    val text = [
        "the quick brown fox",
        "jumps over",
        "the lazy dog"
    ];

    val lines = Channel<string>(10);
    val counts = Channel<int>(10);
    val wg = concurrent.newWaitGroup();

    // Queue the work, then one sentinel per worker
    for val line in text {
        lines.send(line);
    }
    lines.send("");
    lines.send("");

    // Start worker pool
    wg.add(2);
    go counter(lines, counts, wg);
    go counter(lines, counts, wg);

    wg.wait();

    // Collect results
    var total = 0;
    for val line in text {
        total += counts.receive();
    }

    println("Total words: " + total);  // Total words: 9
}
```

## Quick Reference

| Primitive | Purpose | Example |
|-----------|---------|---------|
| `go` | Launch goroutine | `go work(1);` or `go fn() { ... };` |
| `concurrent.go()` | Launch goroutine from a lambda | `concurrent.go(() => work())` |
| `Channel<T>(n)` | Create channel | `val ch = Channel<int>(5)` |
| `ch.send(v)` | Send to channel | `ch.send(42)` |
| `ch.receive()` | Receive from channel | `val v = ch.receive()` |
| `ch.close()` | Close channel | `ch.close()` |
| `newWaitGroup()` | Create wait group | `val wg = concurrent.newWaitGroup()` |
| `wg.add(n)` | Add to wait count | `wg.add(1)` |
| `wg.done()` | Decrement count | `wg.done()` |
| `wg.wait()` | Wait for completion | `wg.wait()` |
| `newMutex()` | Create mutex | `val m = concurrent.newMutex()` |
| `m.lock()` | Acquire lock | `m.lock()` |
| `m.unlock()` | Release lock | `m.unlock()` |
| `sleep(ms)` | Sleep milliseconds | `concurrent.sleep(100)` |

## Next Steps

- [Async Programming](/guide/async) - Async/await patterns
- [Advanced Features](/guide/advanced-features) - Defer, channels operators
- [Error Handling](/guide/error-handling) - Handling errors in concurrent code
