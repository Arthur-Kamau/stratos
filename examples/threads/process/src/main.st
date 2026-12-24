package main;

use concurrent;

// Runs an activity (see activity.st) in the background and reads its results as
// they arrive.
fn main() {
    val activity = MyActivity("squares");
    activity.init(5);

    // run() goes on in a goroutine; main keeps reading from the results channel
    go activity.run();

    var total = 0;
    loop {
        val value = activity.results.receive();
        if value == None {
            break; // the channel was closed: the activity is done
        }
        println("result: ${value}");
        total = total + value;
    }
    println("total: ${total}");

    activity.destroy();
}
