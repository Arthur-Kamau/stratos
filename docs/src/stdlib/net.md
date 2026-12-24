---
title: net
---

# Package: net

## Dependencies

- concurrent
- strings
- os

## Functions

### `dial(network: string, address: string) Result<Conn,Error>`

*Native function*

::: warning Not implemented yet
`net.dial` is declared but has no implementation. Calling it is a compile error.
:::

**Source:** [std/net/init.st:66](std/net/init.st#L66)

---

### `dialTCP(addr: string, port: int) Result<Conn,Error>`

*Native function*

::: warning Not implemented yet
`net.dialTCP` is declared but has no implementation. Calling it is a compile error.
:::

**Source:** [std/net/init.st:67](std/net/init.st#L67)

---

### `listen(network: string, address: string) Result<Listener,Error>`

*Native function*

::: warning Not implemented yet
`net.listen` is declared but has no implementation. Calling it is a compile error.
:::

**Source:** [std/net/init.st:68](std/net/init.st#L68)

---

### `listenTCP(addr: string, port: int) Result<Listener,Error>`

*Native function*

::: warning Not implemented yet
`net.listenTCP` is declared but has no implementation. Calling it is a compile error.
:::

**Source:** [std/net/init.st:69](std/net/init.st#L69)

---

### `dialUDP(addr: string, port: int) Result<UDPConn,Error>`

*Native function*

::: warning Not implemented yet
`net.dialUDP` is declared but has no implementation. Calling it is a compile error.
:::

**Source:** [std/net/init.st:72](std/net/init.st#L72)

---

### `listenUDP(addr: string, port: int) Result<UDPConn,Error>`

*Native function*

::: warning Not implemented yet
`net.listenUDP` is declared but has no implementation. Calling it is a compile error.
:::

**Source:** [std/net/init.st:73](std/net/init.st#L73)

---

### `parseIP(s: string) Result<IPAddr,Error>`

*Native function*

::: warning Not implemented yet
`net.parseIP` is declared but has no implementation. Calling it is a compile error.
:::

**Source:** [std/net/init.st:76](std/net/init.st#L76)

---

### `resolveTCPAddr(addr: string) Result<IPAddr,Error>`

*Native function*

::: warning Not implemented yet
`net.resolveTCPAddr` is declared but has no implementation. Calling it is a compile error.
:::

**Source:** [std/net/init.st:77](std/net/init.st#L77)

---

### `resolveUDPAddr(addr: string) Result<IPAddr,Error>`

*Native function*

::: warning Not implemented yet
`net.resolveUDPAddr` is declared but has no implementation. Calling it is a compile error.
:::

**Source:** [std/net/init.st:78](std/net/init.st#L78)

---

### `lookupHost(host: string) Result<Array<string>,Error>`

*Native function*

::: warning Not implemented yet
`net.lookupHost` is declared but has no implementation. Calling it is a compile error.
:::

**Source:** [std/net/init.st:81](std/net/init.st#L81)

---

### `lookupIP(host: string) Result<Array<IPAddr>,Error>`

*Native function*

::: warning Not implemented yet
`net.lookupIP` is declared but has no implementation. Calling it is a compile error.
:::

**Source:** [std/net/init.st:82](std/net/init.st#L82)

---

### `newTCPServer(addr: string, port: int, handler: Function<Conn,void>) TCPServer`

**Source:** [std/net/init.st:129](std/net/init.st#L129)

---

### `connectTCP(addr: string, port: int) Result<Conn,Error>`

**Source:** [std/net/init.st:134](std/net/init.st#L134)

---

### `readLine(conn: Conn) string`

**Source:** [std/net/init.st:139](std/net/init.st#L139)

---

### `writeLine(conn: Conn, line: string) int`

**Source:** [std/net/init.st:161](std/net/init.st#L161)

---

### `copy(dst: Conn, src: Conn) int`

**Source:** [std/net/init.st:166](std/net/init.st#L166)

---

### `pipe(conn1: Conn, conn2: Conn) void`

**Source:** [std/net/init.st:184](std/net/init.st#L184)

---

### `newUDPServer(addr: string, port: int, handler: Function<Array<byte>,string,int,Array<byte>>) UDPServer`

**Source:** [std/net/init.st:240](std/net/init.st#L240)

---

### `isReachable(host: string, port: int, timeoutMs: int) bool`

**Source:** [std/net/init.st:245](std/net/init.st#L245)

---

### `getLocalIPs() Array<string>`

**Source:** [std/net/init.st:258](std/net/init.st#L258)

---

## Classes

### Class: `Conn`

**Properties:**

- `fd: int`
- `addr: string`
- `port: int`

**Methods:**

#### `read(buffer: Array<byte>) int`

#### `write(data: Array<byte>) int`

#### `readString(maxBytes: int) string`

#### `writeString(data: string) int`

#### `close() void`

#### `setTimeout(ms: int) void`

**Source:** [std/net/init.st:20](std/net/init.st#L20)

---

### Class: `Listener`

**Properties:**

- `fd: int`
- `addr: string`
- `port: int`

**Methods:**

#### `accept() Result<Conn,Error>`

#### `close() void`

**Source:** [std/net/init.st:33](std/net/init.st#L33)

---

### Class: `UDPConn`

**Properties:**

- `fd: int`
- `addr: string`
- `port: int`

**Methods:**

#### `readFrom(buffer: Array<byte>) Pair<int,string>`

#### `writeTo(data: Array<byte>, addr: string, port: int) int`

#### `close() void`

**Source:** [std/net/init.st:42](std/net/init.st#L42)

---

### Class: `IPAddr`

**Properties:**

- `ip: string`
- `port: int`

**Methods:**

#### `toString() string`

#### `isIPv4() bool`

#### `isIPv6() bool`

**Source:** [std/net/init.st:52](std/net/init.st#L52)

---

### Class: `TCPServer`

**Properties:**

- `listener: Listener`
- `handler: Function<Conn,void>`
- `running: bool`

**Methods:**

#### `constructor(addr: string, port: int, handleFn: Function<Conn,void>) void`

#### `start() void`

#### `stop() void`

**Source:** [std/net/init.st:89](std/net/init.st#L89)

---

### Class: `UDPServer`

**Properties:**

- `conn: UDPConn`
- `handler: Function<Array<byte>,string,int,Array<byte>>`
- `running: bool`

**Methods:**

#### `constructor(addr: string, port: int, handleFn: Function<Array<byte>,string,int,Array<byte>>) void`

#### `start() void`

#### `stop() void`

**Source:** [std/net/init.st:202](std/net/init.st#L202)

---

## Enums

### Enum: `SocketType`

**Variants:**

- `TCP`
- `UDP`
- `UNIX`


---
