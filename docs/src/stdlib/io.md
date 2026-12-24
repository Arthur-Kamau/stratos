---
title: io
---

# Package: io

## Dependencies

- strings

## Functions

### `readFile(path: string) Result<string,Error>`

*Native function*

**Source:** [std/io/init.st:82](std/io/init.st#L82)

---

### `readBytes(path: string) Result<Array<byte>,Error>`

*Native function*

**Source:** [std/io/init.st:83](std/io/init.st#L83)

---

### `writeFile(path: string, content: string) Result<bool,Error>`

*Native function*

**Source:** [std/io/init.st:86](std/io/init.st#L86)

---

### `appendFile(path: string, content: string) Result<bool,Error>`

*Native function*

**Source:** [std/io/init.st:87](std/io/init.st#L87)

---

### `writeBytes(path: string, data: Array<byte>) Result<bool,Error>`

*Native function*

**Source:** [std/io/init.st:88](std/io/init.st#L88)

---

### `open(path: string, mode: string) Result<File,Error>`

*Native function*

**Source:** [std/io/init.st:91](std/io/init.st#L91)

---

### `create(path: string) Result<File,Error>`

*Native function*

**Source:** [std/io/init.st:92](std/io/init.st#L92)

---

### `remove(path: string) Result<bool,Error>`

*Native function*

**Source:** [std/io/init.st:93](std/io/init.st#L93)

---

### `rename(oldPath: string, newPath: string) Result<bool,Error>`

*Native function*

**Source:** [std/io/init.st:94](std/io/init.st#L94)

---

### `copy(src: string, dst: string) Result<bool,Error>`

*Native function*

**Source:** [std/io/init.st:95](std/io/init.st#L95)

---

### `mkdir(path: string) Result<bool,Error>`

*Native function*

**Source:** [std/io/init.st:98](std/io/init.st#L98)

---

### `mkdirAll(path: string) Result<bool,Error>`

*Native function*

**Source:** [std/io/init.st:99](std/io/init.st#L99)

---

### `removeDir(path: string) Result<bool,Error>`

*Native function*

**Source:** [std/io/init.st:100](std/io/init.st#L100)

---

### `removeDirAll(path: string) Result<bool,Error>`

*Native function*

**Source:** [std/io/init.st:101](std/io/init.st#L101)

---

### `readDir(path: string) Result<Array<FileInfo>,Error>`

*Native function*

**Source:** [std/io/init.st:102](std/io/init.st#L102)

---

### `exists(path: string) bool`

*Native function*

**Source:** [std/io/init.st:105](std/io/init.st#L105)

---

### `isFile(path: string) bool`

*Native function*

**Source:** [std/io/init.st:106](std/io/init.st#L106)

---

### `isDirectory(path: string) bool`

*Native function*

**Source:** [std/io/init.st:107](std/io/init.st#L107)

---

### `fileSize(path: string) Result<int,Error>`

*Native function*

**Source:** [std/io/init.st:108](std/io/init.st#L108)

---

### `stat(path: string) Result<FileInfo,Error>`

*Native function*

**Source:** [std/io/init.st:109](std/io/init.st#L109)

---

### `pathJoin(parts: Array<string>) string`

*Native function*

**Source:** [std/io/init.st:112](std/io/init.st#L112)

---

### `basename(path: string) string`

*Native function*

**Source:** [std/io/init.st:113](std/io/init.st#L113)

---

### `dirname(path: string) string`

*Native function*

**Source:** [std/io/init.st:114](std/io/init.st#L114)

---

### `extension(path: string) string`

*Native function*

**Source:** [std/io/init.st:115](std/io/init.st#L115)

---

### `absolute(path: string) string`

*Native function*

**Source:** [std/io/init.st:116](std/io/init.st#L116)

---

### `tempFile(pattern: string) Result<File,Error>`

*Native function*

**Source:** [std/io/init.st:119](std/io/init.st#L119)

---

### `tempDir(pattern: string) Result<string,Error>`

*Native function*

**Source:** [std/io/init.st:120](std/io/init.st#L120)

---

### `readLines(path: string) Array<string>`

**Source:** [std/io/init.st:127](std/io/init.st#L127)

---

### `writeLines(path: string, lines: Array<string>) Result<bool,Error>`

**Source:** [std/io/init.st:138](std/io/init.st#L138)

---

### `appendLine(path: string, line: string) Result<bool,Error>`

**Source:** [std/io/init.st:144](std/io/init.st#L144)

---

### `hasExtension(path: string, ext: string) bool`

**Source:** [std/io/init.st:149](std/io/init.st#L149)

---

### `listFiles(path: string, filter: Function<FileInfo,bool>) Array<FileInfo>`

**Source:** [std/io/init.st:154](std/io/init.st#L154)

---

### `ensureDir(path: string) Result<bool,Error>`

**Source:** [std/io/init.st:188](std/io/init.st#L188)

---

### `walk(root: string, visitor: any) bool`

**Source:** [std/io/init.st:198](std/io/init.st#L198)

---

## Classes

### Class: `File`

**Properties:**

- `path: string`
- `handle: int`
- `mode: string`

**Methods:**

#### `readAll() string`

#### `readLine() string`

#### `write(data: string) Result<int,Error>`

#### `close() void`

**Source:** [std/io/init.st:12](std/io/init.st#L12)

---

### Class: `Result`

**Properties:**

- `value: T`
- `error: E`
- `isOk: bool`

**Methods:**

#### `ok() bool`

#### `err() E`

#### `unwrap() T`

**Source:** [std/io/init.st:24](std/io/init.st#L24)

---

### Class: `Error`

**Properties:**

- `message: string`

**Methods:**

#### `constructor(msg: string) void`

**Source:** [std/io/init.st:46](std/io/init.st#L46)

---

### Class: `FileInfo`

**Properties:**

- `fileName: string`
- `size: int`
- `isDir: bool`
- `modTime: int`

**Methods:**

#### `getName() string`

#### `getSize() int`

#### `getIsDir() bool`

#### `getModTime() int`

**Source:** [std/io/init.st:54](std/io/init.st#L54)

---
