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

**Source:** [std/os/init.st:54](std/os/init.st#L54)

---

### `setenv(key: string, value: string) void`

*Native function*

**Source:** [std/os/init.st:55](std/os/init.st#L55)

---

### `unsetenv(key: string) void`

*Native function*

**Source:** [std/os/init.st:56](std/os/init.st#L56)

---

### `environ() Map<string,string>`

*Native function*

**Source:** [std/os/init.st:57](std/os/init.st#L57)

---

### `args() Array<string>`

*Native function*

**Source:** [std/os/init.st:62](std/os/init.st#L62)

---

### `getpid() int`

*Native function*

**Source:** [std/os/init.st:64](std/os/init.st#L64)

---

### `getppid() int`

*Native function*

**Source:** [std/os/init.st:65](std/os/init.st#L65)

---

### `getuid() int`

*Native function*

**Source:** [std/os/init.st:66](std/os/init.st#L66)

---

### `getgid() int`

*Native function*

**Source:** [std/os/init.st:67](std/os/init.st#L67)

---

### `platform() Platform`

*Native function*

**Source:** [std/os/init.st:70](std/os/init.st#L70)

---

### `arch() Arch`

*Native function*

**Source:** [std/os/init.st:71](std/os/init.st#L71)

---

### `hostname() string`

*Native function*

**Source:** [std/os/init.st:72](std/os/init.st#L72)

---

### `homedir() string`

*Native function*

**Source:** [std/os/init.st:73](std/os/init.st#L73)

---

### `tmpdir() string`

*Native function*

**Source:** [std/os/init.st:74](std/os/init.st#L74)

---

### `cpuCount() int`

*Native function*

**Source:** [std/os/init.st:75](std/os/init.st#L75)

---

### `totalMemory() int`

*Native function*

**Source:** [std/os/init.st:76](std/os/init.st#L76)

---

### `freeMemory() int`

*Native function*

**Source:** [std/os/init.st:77](std/os/init.st#L77)

---

### `exec(command: string, args: Array<string>) Result<int,Error>`

*Native function*

**Source:** [std/os/init.st:80](std/os/init.st#L80)

---

### `execWithOutput(command: string, args: Array<string>) Result<string,Error>`

*Native function*

**Source:** [std/os/init.st:81](std/os/init.st#L81)

---

### `spawn(command: string, args: Array<string>) Result<Process,Error>`

*Native function*

**Source:** [std/os/init.st:82](std/os/init.st#L82)

---

### `system(command: string) int`

*Native function*

**Source:** [std/os/init.st:83](std/os/init.st#L83)

---

### `exit(code: int) void`

*Native function*

**Source:** [std/os/init.st:86](std/os/init.st#L86)

---

### `abort() void`

*Native function*

**Source:** [std/os/init.st:87](std/os/init.st#L87)

---

### `getcwd() string`

*Native function*

**Source:** [std/os/init.st:90](std/os/init.st#L90)

---

### `chdir(path: string) Result<void,Error>`

*Native function*

**Source:** [std/os/init.st:91](std/os/init.st#L91)

---

### `getUsername() string`

*Native function*

**Source:** [std/os/init.st:94](std/os/init.st#L94)

---

### `getUserHome() string`

*Native function*

**Source:** [std/os/init.st:95](std/os/init.st#L95)

---

### `signal(sig: int, handler: Function) void`

*Native function*

**Source:** [std/os/init.st:98](std/os/init.st#L98)

---

### `getEnvOr(key: string, defaultValue: string) string`

**Source:** [std/os/init.st:105](std/os/init.st#L105)

---

### `hasEnv(key: string) bool`

**Source:** [std/os/init.st:114](std/os/init.st#L114)

---

### `run(command: string) Result<string,Error>`

**Source:** [std/os/init.st:119](std/os/init.st#L119)

---

### `runWithArgs(command: string, args: Array<string>) Result<string,Error>`

**Source:** [std/os/init.st:124](std/os/init.st#L124)

---

### `runSuccess(command: string) bool`

**Source:** [std/os/init.st:129](std/os/init.st#L129)

---

### `getSystemInfo() SystemInfo`

**Source:** [std/os/init.st:147](std/os/init.st#L147)

---

### `isLinux() bool`

**Source:** [std/os/init.st:159](std/os/init.st#L159)

---

### `isDarwin() bool`

**Source:** [std/os/init.st:163](std/os/init.st#L163)

---

### `isWindows() bool`

**Source:** [std/os/init.st:167](std/os/init.st#L167)

---

### `joinPath(parts: Array<string>) string`

**Source:** [std/os/init.st:172](std/os/init.st#L172)

---

### `expandPath(path: string) string`

**Source:** [std/os/init.st:177](std/os/init.st#L177)

---

### `which(command: string) string?`

**Source:** [std/os/init.st:185](std/os/init.st#L185)

---

### `commandExists(command: string) bool`

**Source:** [std/os/init.st:201](std/os/init.st#L201)

---

### `shell(command: string) Result<string,Error>`

**Source:** [std/os/init.st:206](std/os/init.st#L206)

---

### `pipe(commands: Array<string>) Result<string,Error>`

**Source:** [std/os/init.st:214](std/os/init.st#L214)

---

### `newEnvironment() Environment`

**Source:** [std/os/init.st:271](std/os/init.st#L271)

---

### `withEnv(vars: Map<string,string>, action: Function) void`

**Source:** [std/os/init.st:276](std/os/init.st#L276)

---

### `getCurrentProcess() Process`

**Source:** [std/os/init.st:293](std/os/init.st#L293)

---

### `uptime() int`

**Source:** [std/os/init.st:303](std/os/init.st#L303)

---

### `loadAverage() Array<double>`

**Source:** [std/os/init.st:319](std/os/init.st#L319)

---

### `pathSeparator() string`

**Source:** [std/os/init.st:333](std/os/init.st#L333)

---

### `lineEnding() string`

**Source:** [std/os/init.st:338](std/os/init.st#L338)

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

### Class: `EnvVars`

**Properties:**

- `vars: Map<string,string>`

**Methods:**

#### `get(key: string) string`

#### `set(key: string, value: string) void`

#### `unset(key: string) void`

#### `has(key: string) bool`

#### `all() Map<string,string>`

**Source:** [std/os/init.st:39](std/os/init.st#L39)

---

### Class: `SystemInfo`

**Properties:**

- `platform: Platform`
- `arch: Arch`
- `hostname: string`
- `cpuCount: int`
- `totalMemory: int`
- `freeMemory: int`

**Source:** [std/os/init.st:138](std/os/init.st#L138)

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

**Source:** [std/os/init.st:233](std/os/init.st#L233)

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
