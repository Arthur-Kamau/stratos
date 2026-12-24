---
title: ffi
---

# Package: ffi

## Functions

### `load(path: string) int`

*Native function*

**Source:** [std/ffi/init.st:7](std/ffi/init.st#L7)

---

### `unload(libraryId: int) void`

*Native function*

**Source:** [std/ffi/init.st:11](std/ffi/init.st#L11)

---

### `call(libraryId: int, functionName: string, returnType: string, paramTypes: array, args: array) int`

*Native function*

**Source:** [std/ffi/init.st:16](std/ffi/init.st#L16)

---

### `callVoid(libraryId: int, functionName: string, paramTypes: array, args: array) void`

*Native function*

**Source:** [std/ffi/init.st:20](std/ffi/init.st#L20)

---

### `callInt(libraryId: int, functionName: string, paramTypes: array, args: array) int`

*Native function*

**Source:** [std/ffi/init.st:24](std/ffi/init.st#L24)

---

### `callDouble(libraryId: int, functionName: string, paramTypes: array, args: array) double`

*Native function*

**Source:** [std/ffi/init.st:28](std/ffi/init.st#L28)

---
