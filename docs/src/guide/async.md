# Asynchronous Programming

Stratos has `async`/`await` syntax for code that waits on slow operations such as timers, network calls and file access.

Calling an `async` function starts it as a task and returns a `Future` straight away. `await` waits for a Future and gives its value. Tasks interleave: while one is waiting (in `async.delay`, for example) the others run. Like goroutines, they take turns on one thread rather than running on several CPU cores.

::: info HTTP
There is no `net.get` / `net.post`. The examples on this page use `async.delay` to stand in for slow work; see the [standard library reference](/reference/stdlib) for the networking modules.
:::

## Understanding Async Functions

Declare a function `async` and use `await` to wait for its result:

```stratos
package main;

use async;

async fn fetchData(id: int) string {
    await async.delay(100);  // stands in for a slow operation
    return "record " + id;
}

async fn main() {
    val data = await fetchData(7);
    println(data);  // record 7
}
```

::: tip Return types
Write the type of the value the function produces (`string` above). The longer spelling `Future<string>` is accepted and means the same thing.
:::

## Await Keyword

`await` can only be used inside an `async` function. It waits for the call to finish and gives you its value:

```stratos
package main;

use async;
use log;

class User {
    pub var name: string;
    pub var id: int;

    constructor(name: string, id: int) {
        this.name = name;
        this.id = id;
    }
}

async fn getUserData(userId: int) Future<User> {
    log.info("Fetching user " + userId);
    await async.delay(50);
    return User("User" + userId, userId);
}

async fn main() {
    val user = await getUserData(123);
    log.info("Got user: " + user.name);
}
```

## Async Main Function

The main function can be async so that it can use `await`:

```stratos
package main;

use async;
use log;

async fn main() {
    log.info("Starting async program");

    await async.delay(1000);  // Wait for 1000 milliseconds (1 second)

    log.info("Done!");
}
```

## Running Several Operations

`await`ing each call as you make it runs them one after another:

```stratos
package main;

use async;

async fn task1() int {
    await async.delay(100);
    return 1;
}

async fn task2() int {
    await async.delay(200);
    return 2;
}

async fn task3() int {
    await async.delay(150);
    return 3;
}

async fn main() {
    // Total time: about 450ms (100 + 200 + 150)
    val r1 = await task1();
    val r2 = await task2();
    val r3 = await task3();

    println("Results: ${r1}, ${r2}, ${r3}");  // Results: 1, 2, 3
}
```

To overlap them, start the calls first and `await` the Futures afterwards:

```stratos
package main;

use async;

async fn work(name: string, ms: int) string {
    println("start " + name);
    await async.delay(ms);
    println("end " + name);
    return name;
}

async fn main() {
    // Both are running before either is awaited: about 120ms in total, not 140
    val slow = work("slow", 120);
    val fast = work("fast", 20);

    val a = await slow;
    val b = await fast;
    println("${a} ${b}");
}
```

Output:
```
start slow
start fast
end fast
end slow
slow fast
```

An async call written as a statement on its own (`work("x", 10);`) is awaited: the next statement runs after it has finished.

### all, race and timeout

```stratos
package main;

use async;

async fn after(ms: int, value: int) int {
    await async.delay(ms);
    return value;
}

async fn main() {
    // all: wait for every Future; results come back in the order given
    val results = await async.all([after(60, 1), after(10, 2), after(30, 3)]);
    println(results);  // [1, 2, 3]

    // race: the value of whichever finishes first
    val first = await async.race([after(150, 1), after(10, 2)]);
    println(first);    // 2

    // timeout: the value, or an error if it takes longer than the limit
    val quick = await async.timeout(after(10, 7), 500);
    println(quick);    // 7

    try {
        await async.timeout(after(400, 7), 30);
    } catch (e) {
        println("timeout: " + e.message);  // timeout: Timed out after 30 ms
    }
}
```

If any task given to `async.all` throws, `await async.all(...)` throws that error. The tasks that lose a `race` or exceed a `timeout` are not cancelled: they keep running to their end, and the program waits for them before it exits.

### then and catch

A Future has `then` and `catch` methods that return a new Future, for transforming a result or recovering from an error without `await`ing in between:

```stratos
package main;

use async;

async fn value(n: int) int {
    await async.delay(10);
    return n;
}

async fn broken() int {
    throw "broken";
}

async fn main() {
    val doubled = value(4).then((n) => n * 2).then((n) => n + 1);
    println(await doubled);   // 9

    val rescued = broken().catch((e) => -1);
    println(await rescued);   // -1

    val f = value(9);
    println(f.isDone());      // false
    println(await f);         // 9
    println(f.isDone());      // true
}
```

An error thrown inside an async function surfaces at the `await`, where `try`/`catch` handles it as usual.

The `async` module also has helpers that run two or three callbacks and wait for all of them:

```stratos
package main;

use async;

async fn main() {
    val done = await async.parallel2(
        () => println("first task"),
        () => println("second task")
    );
    println(done);  // true
}
```

## Async Helpers

| Function | Purpose |
|----------|---------|
| `async.delay(ms)` | Wait for `ms` milliseconds |
| `async.delayValue(ms, value)` | Wait, then produce `value` |
| `async.sequence2(a, b)`, `async.sequence3(a, b, c)` | Run callbacks in order |
| `async.parallel2(a, b)`, `async.parallel3(a, b, c)` | Run callbacks and wait for all |
| `async.delayThen(ms, task)` | Wait, then run `task` |
| `async.repeatWithDelay(task, count, ms)` | Run `task` `count` times with a pause between runs |
| `async.retryWithBackoff(task, maxAttempts, initialMs)` | Run `task` with a growing pause between attempts |
| `async.withMinDuration(task, ms)` | Run `task` and take at least `ms` |

```stratos
package main;

use async;

async fn main() {
    val value = await async.delayValue(10, 7);
    println(value);  // 7

    val count = await async.repeatWithDelay(() => println("tick"), 3, 10);
    println("ran ${count} times");  // ran 3 times
}
```

## Error Handling with Result

Return a `Result` from an async function to make failure part of its type:

```stratos
package main;

use async;

async fn fetchUser(userId: int) Result<string, string> {
    await async.delay(10);

    if (userId <= 0) {
        return Err("User not found: " + userId);
    }
    return Ok("User" + userId);
}

async fn main() {
    val result = await fetchUser(123);

    when (result) {
        Ok(user) -> println("User: " + user);    // User: User123
        Err(e) -> println("Error: " + e);
    }

    val missing = await fetchUser(0);

    when (missing) {
        Ok(user) -> println("User: " + user);
        Err(e) -> println("Error: " + e);        // Error: User not found: 0
    }
}
```

::: tip Result vs Exceptions
Using `Result<T, E>` makes error handling explicit and forces you to handle both success and error cases. An error thrown inside an async function can also be caught with `try`/`catch` around the `await`.
:::

```stratos
package main;

use async;

async fn risky(ok: bool) int {
    await async.delay(5);
    if (!ok) {
        throw Error("operation failed");
    }
    return 1;
}

async fn main() {
    try {
        val value = await risky(false);
        println(value);
    } catch (error) {
        println("Caught: " + error.message);  // Caught: operation failed
    }
}
```

## Working with Options

```stratos
package main;

use async;

async fn findUser(userId: int) Optional<string> {
    await async.delay(10);

    if (userId <= 0) {
        return None;
    }
    return Some("User" + userId);
}

async fn main() {
    val user = await findUser(123);

    when (user) {
        Some(u) -> println("User: " + u);   // User: User123
        None -> println("User not found");
    }
}
```

## Common Patterns

### Retry Logic

```stratos
package main;

use async;

var calls = 0;

async fn unreliable() Result<string, string> {
    await async.delay(10);
    calls++;
    if (calls < 3) {
        return Err("temporary failure");
    }
    return Ok("data");
}

async fn fetchWithRetry(maxRetries: int) Result<string, string> {
    var attempts = 0;

    while (attempts < maxRetries) {
        val result = await unreliable();

        when (result) {
            Ok(value) -> return Ok(value);
            Err(e) -> println("Attempt ${attempts + 1} failed: " + e);
        }

        attempts += 1;
        await async.delay(10 * attempts);  // Wait longer after each failure
    }

    return Err("Max retries exceeded");
}

async fn main() {
    val result = await fetchWithRetry(5);

    when (result) {
        Ok(value) -> println("Got: " + value);
        Err(e) -> println("Gave up: " + e);
    }
}
```

Output:
```
Attempt 1 failed: temporary failure
Attempt 2 failed: temporary failure
Got: data
```

### Graceful Degradation

```stratos
package main;

use async;

async fn load(source: string) Result<string, string> {
    await async.delay(10);
    if (source == "primary") {
        return Err("primary is down");
    }
    return Ok("data from " + source);
}

async fn loadWithFallback() string {
    val result = await load("primary");

    when (result) {
        Ok(data) -> return data;
        Err(e) -> println("Primary failed, trying fallback");
    }

    val fallback = await load("fallback");
    return when (fallback) {
        Ok(data) -> data;
        Err(e) -> "no data";
    };
}

async fn main() {
    println(await loadWithFallback());
}
```

Output:
```
Primary failed, trying fallback
data from fallback
```

## Best Practices

::: tip Use async/await
Prefer `async`/`await` over nested callbacks. The code reads top to bottom.
:::

::: tip Error handling
Return `Result<T, E>` from async functions that can fail in expected ways, and handle both cases with `when`.
:::

::: tip Start first, await later
`await f()` on each call runs the calls in sequence. To overlap work, start the calls, keep the Futures, and `await` them afterwards or pass them to `async.all`.
:::

## Async Quick Reference

| Feature | Syntax | Purpose |
|---------|--------|---------|
| Async function | `async fn name() T` | Function that can use `await` |
| Await | `await call()` | Wait for the result |
| Async main | `async fn main()` | Async entry point |
| Delay | `await async.delay(ms)` | Wait (milliseconds) |
| Result | `Result<T, E>` | Success or error |
| Optional | `Optional<T>` | Value or None |
| Start without waiting | `val f = call()` | A `Future` for a running task |
| All | `await async.all([f1, f2])` | Array of every result |
| Race | `await async.race([f1, f2])` | First result |
| Timeout | `await async.timeout(f, ms)` | Result, or an error after `ms` |
| Chain | `f.then((v) => ...)`, `f.catch((e) => ...)` | New Future from the result or the error |

## Next Steps

- [Error Handling](/guide/error-handling) - Deep dive into Result and error handling
- [Concurrency](/guide/concurrency) - Run work at the same time with goroutines and channels
- [Standard Library - async](/reference/stdlib#async) - Full async module API reference
- [Pattern Matching](/guide/control-flow#pattern-matching-when) - Learn more about match expressions
