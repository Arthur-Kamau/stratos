---
title: websocket
---

# Package: websocket

## Functions

### `connect(url: string) int`

*Native function*

**Source:** [std/websocket/init.st:10](std/websocket/init.st#L10)

---

### `send(wsId: int, message: string) void`

*Native function*

**Source:** [std/websocket/init.st:14](std/websocket/init.st#L14)

---

### `receive(wsId: int) string`

*Native function*

**Source:** [std/websocket/init.st:19](std/websocket/init.st#L19)

---

### `close(wsId: int) void`

*Native function*

**Source:** [std/websocket/init.st:23](std/websocket/init.st#L23)

---

### `isConnected(wsId: int) bool`

*Native function*

**Source:** [std/websocket/init.st:28](std/websocket/init.st#L28)

---

### `createServer(port: int) int`

*Native function*

**Source:** [std/websocket/init.st:37](std/websocket/init.st#L37)

---

### `acceptClient(serverId: int) int`

*Native function*

**Source:** [std/websocket/init.st:42](std/websocket/init.st#L42)

---

### `sendToClient(clientId: int, message: string) void`

*Native function*

**Source:** [std/websocket/init.st:46](std/websocket/init.st#L46)

---

### `receiveFromClient(clientId: int) string`

*Native function*

**Source:** [std/websocket/init.st:51](std/websocket/init.st#L51)

---

### `closeClient(clientId: int) void`

*Native function*

**Source:** [std/websocket/init.st:55](std/websocket/init.st#L55)

---

### `closeServer(serverId: int) void`

*Native function*

**Source:** [std/websocket/init.st:59](std/websocket/init.st#L59)

---

### `isClientConnected(clientId: int) bool`

*Native function*

**Source:** [std/websocket/init.st:64](std/websocket/init.st#L64)

---
