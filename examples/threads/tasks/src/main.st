package main;

use async;

// Tasks: an `async fn` starts running when it is called and gives a Future;
// `await` waits for its result.

async fn fetchAge(name: string) int {
    await async.delay(30); // stands for slow work (a query, a request)
    return name.length() * 10;
}

async fn fetchCity(name: string) string {
    await async.delay(10);
    return "${name}ville";
}

async fn run() {
    // One task after the other
    val age = await fetchAge("kamau");
    println("age: ${age}");

    // Two tasks at the same time: both are started before either is awaited
    val ageTask = fetchAge("ada");
    val cityTask = fetchCity("ada");
    println("city: ${await cityTask}, age: ${await ageTask}");

    // Any number of tasks, results in the order given
    val ages = await async.all([fetchAge("al"), fetchAge("bea"), fetchAge("carl")]);
    println("ages: ${ages}");

    // Whichever finishes first
    val first = await async.race([fetchCity("slow"), fetchAge("x")]);
    println("first: ${first}");

    // Give up on a task that takes too long
    try {
        await async.timeout(fetchAge("patience"), 5);
    } catch (e) {
        println("gave up: ${e.message}");
    }

    // Work on a result when it arrives, without waiting here
    val shout = fetchCity("then").then((city) => city.toUpper());
    println("shout: ${await shout}");
}

fn main() {
    run();
    println("done");
}
