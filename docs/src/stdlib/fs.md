---
title: fs
---

# Package: fs

## Functions

### `fopen(filename: string, mode: string) any`

*Native function*

::: warning Not implemented yet
`fs.fopen` is declared but has no implementation. Calling it is a compile error.
:::

**Source:** [std/fs/init.st:5](std/fs/init.st#L5)

---

### `fclose(stream: any) int`

*Native function*

::: warning Not implemented yet
`fs.fclose` is declared but has no implementation. Calling it is a compile error.
:::

**Source:** [std/fs/init.st:6](std/fs/init.st#L6)

---

### `fputs(str: string, stream: any) int`

*Native function*

::: warning Not implemented yet
`fs.fputs` is declared but has no implementation. Calling it is a compile error.
:::

**Source:** [std/fs/init.st:7](std/fs/init.st#L7)

---

## Classes

### Class: `File`

**Properties:**

- `handle: any`
- `path: string`

**Methods:**

#### `constructor(p: string) void`

#### `open(mode: string) void`

#### `close() void`

#### `write(text: string) void`

**Source:** [std/fs/init.st:9](std/fs/init.st#L9)

---
