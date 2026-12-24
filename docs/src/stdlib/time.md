---
title: time
---

# Package: time

## Dependencies

- io

## Functions

### `now() Time`

*Native function*

**Source:** [std/time/init.st:64](std/time/init.st#L64)

---

### `unix(seconds: int) Time`

*Native function*

**Source:** [std/time/init.st:65](std/time/init.st#L65)

---

### `fromMillis(millis: int) Time`

*Native function*

**Source:** [std/time/init.st:66](std/time/init.st#L66)

---

### `parse(value: string, layout: string) Result<Time,Error>`

*Native function*

**Source:** [std/time/init.st:69](std/time/init.st#L69)

---

### `milliseconds(ms: int) Duration`

*Native function*

**Source:** [std/time/init.st:72](std/time/init.st#L72)

---

### `seconds(s: int) Duration`

*Native function*

**Source:** [std/time/init.st:73](std/time/init.st#L73)

---

### `minutes(m: int) Duration`

*Native function*

**Source:** [std/time/init.st:74](std/time/init.st#L74)

---

### `hours(h: int) Duration`

*Native function*

**Source:** [std/time/init.st:75](std/time/init.st#L75)

---

### `days(d: int) Duration`

*Native function*

**Source:** [std/time/init.st:76](std/time/init.st#L76)

---

### `sleep(duration: Duration) void`

*Native function*

**Source:** [std/time/init.st:79](std/time/init.st#L79)

---

### `sleepUntil(time: Time) void`

*Native function*

**Source:** [std/time/init.st:80](std/time/init.st#L80)

---

### `after(duration: Duration) Channel<Time>`

*Native function*

**Source:** [std/time/init.st:83](std/time/init.st#L83)

---

### `tick(interval: Duration) Ticker`

*Native function*

**Source:** [std/time/init.st:84](std/time/init.st#L84)

---

### `newTimer(duration: Duration) Timer`

*Native function*

**Source:** [std/time/init.st:85](std/time/init.st#L85)

---

### `newTicker(interval: Duration) Ticker`

*Native function*

**Source:** [std/time/init.st:86](std/time/init.st#L86)

---

### `date(year: int, month: int, day: int) Time`

*Native function*

**Source:** [std/time/init.st:89](std/time/init.st#L89)

---

### `dateTime(year: int, month: int, day: int, hour: int, minute: int, second: int) Time`

*Native function*

**Source:** [std/time/init.st:90](std/time/init.st#L90)

---

### `isLeapYear(year: int) bool`

**Source:** [std/time/init.st:110](std/time/init.st#L110)

---

### `daysInMonth(year: int, month: int) int`

**Source:** [std/time/init.st:121](std/time/init.st#L121)

---

### `addDays(t: Time, numDays: int) Time`

**Source:** [std/time/init.st:140](std/time/init.st#L140)

---

### `addWeeks(t: Time, weeks: int) Time`

**Source:** [std/time/init.st:145](std/time/init.st#L145)

---

### `addMonths(t: Time, months: int) Time`

**Source:** [std/time/init.st:150](std/time/init.st#L150)

---

### `addYears(t: Time, years: int) Time`

**Source:** [std/time/init.st:155](std/time/init.st#L155)

---

### `startOfDay(t: Time) Time`

**Source:** [std/time/init.st:160](std/time/init.st#L160)

---

### `endOfDay(t: Time) Time`

**Source:** [std/time/init.st:165](std/time/init.st#L165)

---

### `startOfMonth(t: Time) Time`

**Source:** [std/time/init.st:170](std/time/init.st#L170)

---

### `endOfMonth(t: Time) Time`

**Source:** [std/time/init.st:175](std/time/init.st#L175)

---

### `ageInYears(birthDate: Time) int`

**Source:** [std/time/init.st:181](std/time/init.st#L181)

---

### `daysBetween(start: Time, end: Time) int`

**Source:** [std/time/init.st:195](std/time/init.st#L195)

---

### `humanizeDuration(d: Duration) string`

**Source:** [std/time/init.st:201](std/time/init.st#L201)

---

### `measure(callback: Function) Duration`

**Source:** [std/time/init.st:223](std/time/init.st#L223)

---

### `retry(callback: Function<Result>, timeout: Duration, interval: Duration) Result`

**Source:** [std/time/init.st:231](std/time/init.st#L231)

---

## Classes

### Class: `Time`

**Properties:**

- `timestamp: int`

**Methods:**

#### `year() int`

#### `month() int`

#### `day() int`

#### `hour() int`

#### `minute() int`

#### `second() int`

#### `millisecond() int`

#### `format(layout: string) string`

#### `add(duration: Duration) Time`

#### `sub(other: Time) Duration`

#### `before(other: Time) bool`

#### `after(other: Time) bool`

#### `equals(other: Time) bool`

#### `unix() int`

**Source:** [std/time/init.st:12](std/time/init.st#L12)

---

### Class: `Duration`

**Properties:**

- `value: int`

**Methods:**

#### `getHours() double`

#### `getMinutes() double`

#### `getSeconds() double`

#### `getMilliseconds() int`

#### `add(other: Duration) Duration`

#### `sub(other: Duration) Duration`

**Source:** [std/time/init.st:32](std/time/init.st#L32)

---

### Class: `Ticker`

**Properties:**

- `channel: Channel<Time>`
- `interval: Duration`

**Methods:**

#### `stop() void`

**Source:** [std/time/init.st:44](std/time/init.st#L44)

---

### Class: `Timer`

**Properties:**

- `channel: Channel<Time>`
- `duration: Duration`

**Methods:**

#### `stop() void`

#### `reset(duration: Duration) void`

**Source:** [std/time/init.st:51](std/time/init.st#L51)

---

## Variables

- `ANSIC: `

- `UnixDate: `

- `RFC3339: `

- `Kitchen: `

- `DateTime: `

- `DateOnly: `

- `TimeOnly: `
