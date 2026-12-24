---
title: log
---

# Package: log

## Dependencies

- time
- strings
- io

## Functions

### `debug(message: string) void`

*Native function*

**Source:** [std/log/init.st:70](std/log/init.st#L70)

---

### `info(message: string) void`

*Native function*

**Source:** [std/log/init.st:71](std/log/init.st#L71)

---

### `warn(message: string) void`

*Native function*

**Source:** [std/log/init.st:72](std/log/init.st#L72)

---

### `error(message: string) void`

*Native function*

**Source:** [std/log/init.st:73](std/log/init.st#L73)

---

### `fatal(message: string) void`

*Native function*

**Source:** [std/log/init.st:74](std/log/init.st#L74)

---

### `setLevel(level: LogLevel) void`

*Native function*

**Source:** [std/log/init.st:77](std/log/init.st#L77)

---

### `setFormat(format: LogFormat) void`

*Native function*

::: warning Not implemented yet
`log.setFormat` is declared but has no implementation. Calling it is a compile error.
:::

**Source:** [std/log/init.st:78](std/log/init.st#L78)

---

### `setFile(path: string) Result<void,Error>`

*Native function*

::: warning Not implemented yet
`log.setFile` is declared but has no implementation. Calling it is a compile error.
:::

**Source:** [std/log/init.st:82](std/log/init.st#L82)

---

### `newLogger(level: LogLevel, format: LogFormat) Logger`

**Source:** [std/log/init.st:89](std/log/init.st#L89)

---

### `mergeFields(base: Map<string,any>, extra: Map<string,any>) Map<string,any>`

**Source:** [std/log/init.st:96](std/log/init.st#L96)

---

### `debugWith(message: string, fields: Map<string,any>) void`

**Source:** [std/log/init.st:108](std/log/init.st#L108)

---

### `infoWith(message: string, fields: Map<string,any>) void`

**Source:** [std/log/init.st:112](std/log/init.st#L112)

---

### `warnWith(message: string, fields: Map<string,any>) void`

**Source:** [std/log/init.st:116](std/log/init.st#L116)

---

### `errorWith(message: string, fields: Map<string,any>) void`

**Source:** [std/log/init.st:120](std/log/init.st#L120)

---

### `fatalWith(message: string, fields: Map<string,any>) void`

**Source:** [std/log/init.st:124](std/log/init.st#L124)

---

### `formatFields(fields: Map<string,any>) string`

**Source:** [std/log/init.st:128](std/log/init.st#L128)

---

### `infof(format: string, args: Array<any>) void`

**Source:** [std/log/init.st:140](std/log/init.st#L140)

---

### `debugf(format: string, args: Array<any>) void`

**Source:** [std/log/init.st:145](std/log/init.st#L145)

---

### `warnf(format: string, args: Array<any>) void`

**Source:** [std/log/init.st:150](std/log/init.st#L150)

---

### `errorf(format: string, args: Array<any>) void`

**Source:** [std/log/init.st:155](std/log/init.st#L155)

---

### `withContext(fields: Map<string,any>) Logger`

**Source:** [std/log/init.st:161](std/log/init.st#L161)

---

### `startTimer(name: string) LogTimer`

**Source:** [std/log/init.st:187](std/log/init.st#L187)

---

### `logFunction(name: string, callback: Function) any`

**Source:** [std/log/init.st:192](std/log/init.st#L192)

---

## Classes

### Class: `Logger`

**Properties:**

- `level: LogLevel`
- `format: LogFormat`
- `fields: Map<string,any>`

**Methods:**

#### `constructor(level: LogLevel, format: LogFormat, fields: Map<string,any>) void`

#### `debug(message: string, fields: Map<string,any>) void`

#### `info(message: string, fields: Map<string,any>) void`

#### `warn(message: string, fields: Map<string,any>) void`

#### `error(message: string, fields: Map<string,any>) void`

#### `fatal(message: string, fields: Map<string,any>) void`

#### `with(fields: Map<string,any>) Logger`

**Source:** [std/log/init.st:27](std/log/init.st#L27)

---

### Class: `LogTimer`

**Properties:**

- `name: string`
- `startTime: int`

**Methods:**

#### `constructor(timerName: string) void`

#### `elapsed() int`

#### `printLog() void`

**Source:** [std/log/init.st:166](std/log/init.st#L166)

---

## Enums

### Enum: `LogLevel`

**Variants:**

- `DEBUG`
- `INFO`
- `WARN`
- `ERROR`
- `FATAL`


---

### Enum: `LogFormat`

**Variants:**

- `TEXT`
- `JSON`


---

## Variables

- `defaultLogger: `
