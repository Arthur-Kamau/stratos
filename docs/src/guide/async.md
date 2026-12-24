# Asynchronous Programming

Stratos has `async`/`await` syntax for code that waits on slow operations such as timers, network calls and file access.

::: warning Current state of the async runtime
`async fn`, `await` and the helpers in the `async` module shown on this page work. Three things described in earlier versions of this page are not implemented yet:

- **Calls are not concurrent.** An `async` function runs to completion when it is called, so two calls made one after the other take the sum of their times, whether or not you `await` them later.
- **`async.all`, `async.race` and `async.timeout` do not exist**, and a Future has no `.then()` method.
- **There is no `net.get` / `net.post`.** The `net` module provides TCP and UDP sockets; see the [standard library reference](/reference/stdlib).

For work that must run at the same time today, use the `concurrent` module: see [Concurrency](/guide/concurrency).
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

::: warning Statements that start with `async.`
A statement cannot begin with `async.` because the parser reads `async` as the start of an `async fn`. Write `await async.delay(100);` or assign the result (`val ok = async.delay(100);`).
:::

## Running Several Operations

Call each function and `await` its result. The calls run one after another:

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

The `async` module has helpers that run two or three callbacks and wait for all of them:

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

::: warning Blocking operations
`async.delay` blocks the program for its duration, because async calls are not yet concurrent. Use the `concurrent` module for work that must overlap.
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
| `async.all`, `async.race`, `async.timeout` | | Planned, not yet implemented |

## Next Steps

- [Error Handling](/guide/error-handling) - Deep dive into Result and error handling
- [Concurrency](/guide/concurrency) - Run work at the same time with goroutines and channels
- [Standard Library - async](/reference/stdlib#async) - Full async module API reference
- [Pattern Matching](/guide/control-flow#pattern-matching-when) - Learn more about match expressions
