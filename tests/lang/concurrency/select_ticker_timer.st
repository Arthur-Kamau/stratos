package main;

use time;
use concurrent;

// select takes a Ticker or a Timer (or their .channel) as a case
fn main() {
    val ticker = time.newTicker(time.milliseconds(5));
    val stop = time.newTimer(time.milliseconds(200));
    var ticks = 0;
    var running = true;
    while running {
        select {
            case t <- ticker: {
                ticks = ticks + 1;
                if ticks == 3 { running = false; }
            }
            case t <- stop.channel: {
                println("the timer came first");
                running = false;
            }
        }
    }
    ticker.stop();
    stop.stop();
    println("ticks: ${ticks}");

    val once = time.newTimer(time.milliseconds(5));
    select {
        case at <- once:
            println("timer fired");
    }
}
