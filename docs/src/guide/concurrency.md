---
title: Concurrency
description: Goroutines, channels, mutexes, and concurrent programming in Stratos
---

# Concurrency

Stratos provides powerful concurrency primitives inspired by Go, including lightweight goroutines, typed channels, and synchronization primitives.

::: info How goroutines are scheduled
Goroutines interleave: the runtime switches between them, but only one runs Stratos code at any moment, so they do not use several CPU cores. They are the right tool for waiting on several things at once and for structuring a program as communicating tasks. A program does not exit until its goroutines have finished, and if every goroutine is blocked the runtime stops with a `Deadlock` error instead of hanging.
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

Start a function as a goroutine with the `go` statement. The arguments are evaluated when the `go` statement runs, so each goroutine started in a loop gets its own value:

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

    // Launch multiple workers
    for val i in 1..=3 {
        wg.add(1);
        go worker(i, wg);
    }

    // Wait for all workers
    wg.wait();
    println("All workers completed");
}
```

An anonymous function works too: `go fn() { ... };`. It shares the variables of the enclosing function.

::: tip Goroutine Characteristics
- Lightweight: start as many as the problem needs
- Interleaved by the runtime, one at a time (not run in parallel on several cores)
- The program waits for running goroutines before it exits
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

`receive()` blocks until a value arrives. After a channel is closed and emptied, `receive()` returns `None`, which tells the consumer that the producer is finished:

```stratos
package main;

use concurrent;

fn producer(ch: Channel<int>) {
    for val i in 1..=5 {
        ch.send(i);
    }
    ch.close();
}

fn main() {
    val ch = Channel<int>(2);

    go producer(ch);

    while true {
        val value = ch.receive();
        if (value == None) {
            break;  // Channel closed and drained
        }
        println("Received: " + value);
    }

    println(ch.isClosed());  // true
}
```

Output:
```
Received: 1
Received: 2
Received: 3
Received: 4
Received: 5
true
```

::: warning Arrow operators
The Go-style operators `ch <- value` and `<-ch` do not parse as statements or expressions. Use `ch.send(value)` and `ch.receive()`. The arrow form is only valid inside a `select` case.
:::

### Deadlocks

If the main function waits for something no goroutine can provide, the runtime reports it and stops instead of hanging:

```stratos
package main;

use concurrent;

fn main() {
    val ch = Channel<int>();
    println(ch.receive());  // nothing will ever send
}
```

```
Runtime error: Deadlock: receive() can never finish, because no goroutine is left that could make it
```

## WaitGroup

WaitGroup waits for a collection of goroutines to finish:

```stratos
package main;

use concurrent;

fn worker(id: int, wg: WaitGroup) {
    println("Worker " + id + " starting");
    concurrent.sleep(100);
    println("Worker " + id + " done");
    wg.done();
}

fn main() {
    val wg = concurrent.newWaitGroup();

    for val i in 1..=5 {
        wg.add(1);
        go worker(i, wg);
    }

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

    for val i in 1..=3 {
        wg.add(1);
        go worker(i, wg);
    }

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

fn main() {
    val mutex = concurrent.newMutex();
    val wg = concurrent.newWaitGroup();
    var counter = 0;

    // Launch concurrent incrementers
    for i in 0..50 {
        wg.add(1);
        go fn() {
            mutex.lock();
            counter = counter + 1;
            mutex.unlock();
            wg.done();
        };
    }

    wg.wait();
    println("Counter: " + counter);  // Counter: 50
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

A common pattern for processing work concurrently. Workers take jobs from one channel until it is closed, and send results to another:

```stratos
package main;

use concurrent;

fn worker(id: int, jobs: Channel<int>, results: Channel<int>, wg: WaitGroup) {
    defer wg.done();

    while true {
        val job = jobs.receive();
        if (job == None) {
            break;  // No more jobs
        }
        results.send(job * 2);
    }
}

fn main() {
    val numJobs = 6;
    val numWorkers = 3;

    val jobs = Channel<int>(numJobs);
    val results = Channel<int>(numJobs);
    val wg = concurrent.newWaitGroup();

    // Start workers
    for val w in 1..=numWorkers {
        wg.add(1);
        go worker(w, jobs, results, wg);
    }

    // Send jobs
    for val j in 1..=numJobs {
        jobs.send(j);
    }
    jobs.close();

    // Collect results
    var total = 0;
    for val n in 0..numJobs {
        total += results.receive();
    }
    wg.wait();

    println("Total: " + total);  // Total: 42
}
```

## Pipeline Pattern

Chain stages of processing using channels. Each stage closes its output when its input is exhausted:

```stratos
package main;

use concurrent;

fn generate(out: Channel<int>) {
    for val i in 1..=5 {
        out.send(i);
    }
    out.close();
}

fn square(input: Channel<int>, output: Channel<int>) {
    while true {
        val n = input.receive();
        if (n == None) {
            break;
        }
        output.send(n * n);
    }
    output.close();
}

fn main() {
    val naturals = Channel<int>(10);
    val squares = Channel<int>(10);

    go generate(naturals);
    go square(naturals, squares);

    while true {
        val n = squares.receive();
        if (n == None) {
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

Select picks the first case whose channel has a value ready. With an `else` branch it never waits: `else` runs when no channel is ready. Without `else` it blocks until one of the cases can proceed.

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

### Select with a Timeout

`time.after(ms)` returns a channel that receives a value after `ms` milliseconds. Use it as a case to stop waiting:

```stratos
package main;

use concurrent;
use time;

fn main() {
    val results = Channel<string>();

    go fn() {
        concurrent.sleep(50);
        results.send("done");
    };

    // No case is ready yet: select waits for the first one
    select {
        case r <- results:
            println("Result: " + r);
        case t <- time.after(1000):
            println("Timed out");
    }

    val never = Channel<int>();
    select {
        case v <- never:
            println("Value: " + v);
        case t <- time.after(30):
            println("Timed out");
    }
}
```

Output:
```
Result: done
Timed out
```

## Semaphore, Once and RWMutex

```stratos
package main;

use concurrent;

fn main() {
    // A semaphore limits how many goroutines are in a section at once
    val slots = concurrent.newSemaphore(2);
    val wg = concurrent.newWaitGroup();

    for i in 1..=4 {
        wg.add(1);
        go fn() {
            slots.acquire();
            concurrent.sleep(10);   // at most two goroutines are here together
            slots.release();
            wg.done();
        };
    }
    wg.wait();
    println(slots.tryAcquire());    // true (a slot is free again)

    // Once runs its function a single time, however often do() is called
    val once = concurrent.newOnce();
    var calls = 0;
    for i in 0..3 {
        once.do(fn() { calls = calls + 1; });
    }
    println(calls);                 // 1

    // RWMutex: many readers or one writer
    val rw = concurrent.newRWMutex();
    rw.rLock();
    rw.rUnlock();
    rw.lock();
    rw.unlock();

    // goWithArgs starts a function with its arguments in an array
    val sums = concurrent.newBufferedChannel(4);
    concurrent.goWithArgs(fn(a: int, b: int) { sums.send(a + b); }, [2, 3]);
    println(sums.receive());        // 5
}
```

## Atomic Counter

For a counter shared between goroutines, `AtomicInt` needs no mutex:

```stratos
package main;

use concurrent;

fn main() {
    val counter = concurrent.newAtomicInt(0);
    val wg = concurrent.newWaitGroup();

    for i in 0..8 {
        wg.add(1);
        go fn() {
            for j in 0..250 {
                counter.add(1);
            }
            wg.done();
        };
    }
    wg.wait();

    println(counter.load());                    // 2000
    println(counter.compareAndSwap(2000, 0));   // true
    counter.store(9);
    println(counter.load());                    // 9
}
```

The synchronisation types can also be constructed by name: `AtomicInt(0)`, `Semaphore(2)`, `RWMutex()`, `Once()` (as well as `Mutex()` and `WaitGroup()`).

Timers and tickers from the `time` module can also be `select` cases (`case t <- ticker:`); see the [standard library reference](/reference/stdlib#timers-and-tickers).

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

fn main() {
    val counter = SafeCounter();
    val wg = concurrent.newWaitGroup();

    for i in 0..20 {
        wg.add(1);
        go fn() {
            counter.increment();
            wg.done();
        };
    }

    wg.wait();
    println(counter.get());  // 20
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
        if (line == None) {
            break;  // Channel closed: no more lines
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

    // Start worker pool
    for val w in 0..2 {
        wg.add(1);
        go counter(lines, counts, wg);
    }

    // Send the work, then close the channel to stop the workers
    for val line in text {
        lines.send(line);
    }
    lines.close();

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
| `time.after(ms)` | Channel that fires after a delay | `case t <- time.after(500):` |
| `concurrent.newSemaphore(n)` | Limit concurrent access | `sem.acquire(); ... sem.release();` |
| `concurrent.newOnce()` | Run a function once | `once.do(fn() { ... })` |
| `concurrent.newRWMutex()` | Reader/writer lock | `rw.rLock(); rw.rUnlock();` |
| `Channel<T>(n)` | Create channel | `val ch = Channel<int>(5)` |
| `ch.send(v)` | Send to channel | `ch.send(42)` |
| `ch.receive()` | Receive from channel | `val v = ch.receive()` |
| `ch.close()` | Close channel | `ch.close()` |
| `ch.isClosed()` | Has the channel been closed | `if ch.isClosed() { ... }` |
| closed and empty | `receive()` gives `None` | `if (v == None) { break; }` |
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
