---
title: os
---

# Package: os

## Dependencies

- strings
- io

## Functions

### `getenv(key: string) string`

*Native function*

**Source:** [std/os/init.st:44](std/os/init.st#L44)

---

### `setenv(key: string, value: string) void`

*Native function*

**Source:** [std/os/init.st:45](std/os/init.st#L45)

---

### `unsetenv(key: string) void`

*Native function*

**Source:** [std/os/init.st:46](std/os/init.st#L46)

---

### `environ() Map<string,string>`

*Native function*

**Source:** [std/os/init.st:47](std/os/init.st#L47)

---

### `args() Array<string>`

*Native function*

**Source:** [std/os/init.st:52](std/os/init.st#L52)

---

### `getpid() int`

*Native function*

**Source:** [std/os/init.st:54](std/os/init.st#L54)

---

### `getppid() int`

*Native function*

**Source:** [std/os/init.st:55](std/os/init.st#L55)

---

### `getuid() int`

*Native function*

**Source:** [std/os/init.st:56](std/os/init.st#L56)

---

### `getgid() int`

*Native function*

**Source:** [std/os/init.st:57](std/os/init.st#L57)

---

### `platform() Platform`

*Native function*

**Source:** [std/os/init.st:60](std/os/init.st#L60)

---

### `arch() Arch`

*Native function*

**Source:** [std/os/init.st:61](std/os/init.st#L61)

---

### `hostname() string`

*Native function*

**Source:** [std/os/init.st:62](std/os/init.st#L62)

---

### `homedir() string`

*Native function*

**Source:** [std/os/init.st:63](std/os/init.st#L63)

---

### `tmpdir() string`

*Native function*

**Source:** [std/os/init.st:64](std/os/init.st#L64)

---

### `cpuCount() int`

*Native function*

**Source:** [std/os/init.st:65](std/os/init.st#L65)

---

### `totalMemory() int`

*Native function*

**Source:** [std/os/init.st:66](std/os/init.st#L66)

---

### `freeMemory() int`

*Native function*

**Source:** [std/os/init.st:67](std/os/init.st#L67)

---

### `exec(command: string, args: Array<string>) Result<int,Error>`

*Native function*

**Source:** [std/os/init.st:70](std/os/init.st#L70)

---

### `execWithOutput(command: string, args: Array<string>) Result<string,Error>`

*Native function*

**Source:** [std/os/init.st:71](std/os/init.st#L71)

---

### `spawn(command: string, args: Array<string>) Result<Process,Error>`

*Native function*

**Source:** [std/os/init.st:72](std/os/init.st#L72)

---

### `system(command: string) int`

*Native function*

**Source:** [std/os/init.st:73](std/os/init.st#L73)

---

### `exit(code: int) void`

*Native function*

**Source:** [std/os/init.st:76](std/os/init.st#L76)

---

### `abort() void`

*Native function*

**Source:** [std/os/init.st:77](std/os/init.st#L77)

---

### `getcwd() string`

*Native function*

**Source:** [std/os/init.st:80](std/os/init.st#L80)

---

### `chdir(path: string) Result<void,Error>`

*Native function*

**Source:** [std/os/init.st:81](std/os/init.st#L81)

---

### `getUsername() string`

*Native function*

**Source:** [std/os/init.st:84](std/os/init.st#L84)

---

### `getUserHome() string`

*Native function*

**Source:** [std/os/init.st:85](std/os/init.st#L85)

---

### `signal(sig: int, handler: Function) void`

*Native function*

**Source:** [std/os/init.st:88](std/os/init.st#L88)

---

### `getEnvOr(key: string, defaultValue: string) string`

**Source:** [std/os/init.st:95](std/os/init.st#L95)

---

### `hasEnv(key: string) bool`

**Source:** [std/os/init.st:104](std/os/init.st#L104)

---

### `run(command: string) Result<string,Error>`

**Source:** [std/os/init.st:109](std/os/init.st#L109)

---

### `runWithArgs(command: string, args: Array<string>) Result<string,Error>`

**Source:** [std/os/init.st:114](std/os/init.st#L114)

---

### `runSuccess(command: string) bool`

**Source:** [std/os/init.st:119](std/os/init.st#L119)

---

### `getSystemInfo() SystemInfo`

**Source:** [std/os/init.st:137](std/os/init.st#L137)

---

### `isLinux() bool`

**Source:** [std/os/init.st:149](std/os/init.st#L149)

---

### `isDarwin() bool`

**Source:** [std/os/init.st:153](std/os/init.st#L153)

---

### `isWindows() bool`

**Source:** [std/os/init.st:157](std/os/init.st#L157)

---

### `joinPath(parts: Array<string>) string`

**Source:** [std/os/init.st:162](std/os/init.st#L162)

---

### `expandPath(path: string) string`

**Source:** [std/os/init.st:167](std/os/init.st#L167)

---

### `which(command: string) string?`

**Source:** [std/os/init.st:175](std/os/init.st#L175)

---

### `commandExists(command: string) bool`

**Source:** [std/os/init.st:191](std/os/init.st#L191)

---

### `shell(command: string) Result<string,Error>`

**Source:** [std/os/init.st:196](std/os/init.st#L196)

---

### `pipe(commands: Array<string>) Result<string,Error>`

**Source:** [std/os/init.st:204](std/os/init.st#L204)

---

### `newEnvironment() Environment`

**Source:** [std/os/init.st:261](std/os/init.st#L261)

---

### `withEnv(vars: Map<string,string>, action: Function) void`

**Source:** [std/os/init.st:266](std/os/init.st#L266)

---

### `getCurrentProcess() Process`

**Source:** [std/os/init.st:283](std/os/init.st#L283)

---

### `uptime() int`

**Source:** [std/os/init.st:293](std/os/init.st#L293)

---

### `loadAverage() Array<double>`

**Source:** [std/os/init.st:309](std/os/init.st#L309)

---

### `pathSeparator() string`

**Source:** [std/os/init.st:323](std/os/init.st#L323)

---

### `lineEnding() string`

**Source:** [std/os/init.st:328](std/os/init.st#L328)

---

## Classes

### Class: `Process`

**Properties:**

- `pid: int`
- `ppid: int`
- `command: string`
- `args: Array<string>`

**Methods:**

#### `kill(signal: int) Result<void,Error>`

#### `wait() int`

**Source:** [std/os/init.st:29](std/os/init.st#L29)

---

### Class: `SystemInfo`

**Properties:**

- `platform: Platform`
- `arch: Arch`
- `hostname: string`
- `cpuCount: int`
- `totalMemory: int`
- `freeMemory: int`

**Source:** [std/os/init.st:128](std/os/init.st#L128)

---

### Class: `Environment`

**Properties:**

- `vars: Map<string,string>`
- `originalVars: Map<string,string>`

**Methods:**

#### `constructor() void`

#### `get(key: string) string`

#### `set(key: string, value: string) void`

#### `unset(key: string) void`

#### `restore() void`

#### `snapshot() Map<string,string>`

**Source:** [std/os/init.st:223](std/os/init.st#L223)

---

## Enums

### Enum: `Platform`

**Variants:**

- `LINUX`
- `DARWIN`
- `WINDOWS`
- `BSD`
- `UNKNOWN`


---

### Enum: `Arch`

**Variants:**

- `AMD64`
- `ARM64`
- `X86`
- `ARM`
- `UNKNOWN`


---

## Variables

- `SIGINT: `

- `SIGTERM: `

- `SIGKILL: `

- `SIGHUP: `

- `SIGUSR1: `

- `SIGUSR2: `
