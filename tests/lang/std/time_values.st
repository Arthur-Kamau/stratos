package main;

use time;

fn main() {
    val t = time.dateTime(2024, 2, 29, 13, 5, 9);
    println(t.year());
    println(t.month());
    println(t.day());
    println(t.hour());
    println(t.format(time.DateTime));
    println(t.format("Mon Jan _2 2006 03:04PM"));
    println(t.unix());
    val later = t.add(time.hours(12));
    println(later.format(time.DateOnly));
    println(later.after(t));
    println(t.before(later));
    println(later.sub(t).getHours());
    println(time.minutes(2).getMilliseconds());
    println(time.seconds(90).getMinutes());
    val parsed = time.parse("2023-07-04 08:30:00", time.DateTime);
    println(parsed.isOk());
    println(parsed.unwrap().format(time.RFC3339));
    println(time.parse("not a date", time.DateOnly).isErr());
    println(time.unix(86400).format(time.DateOnly));
    println(time.date(1969, 12, 31).unix());
    val before = time.now();
    time.sleep(20);
    time.sleep(time.milliseconds(10));
    println(time.now().sub(before).getMilliseconds() >= 30);
}
