package main;

use concurrent;

// A unit of background work with a life cycle: init() prepares it, run() does the
// work and sends what it produces to `results`, destroy() cleans up.
class MyActivity {
    var name: string;
    var steps: int;
    pub var results: Channel<int>;

    constructor(name: string) {
        this.name = name;
        this.steps = 0;
        this.results = Channel<int>();
    }

    // set up your variables or db connection etc
    pub fn init(steps: int) {
        this.steps = steps;
        println("${this.name}: init with ${steps} steps");
    }

    // the work itself: one result per step, then the channel is closed
    pub fn run() {
        for i in 1..=this.steps {
            this.results.send(i * i);
        }
        this.results.close();
    }

    // once the run is done
    pub fn destroy() {
        println("${this.name}: destroyed");
    }
}
