---
title: zip
---

# Package: zip

## Dependencies

- io

## Functions

### `compress(data: string) Array<byte>`

*Native function*

**Source:** [std/zip/init.st:13](std/zip/init.st#L13)

---

### `decompress(compressed: Array<byte>) string`

*Native function*

**Source:** [std/zip/init.st:14](std/zip/init.st#L14)

---

### `compressFile(inputPath: string, outputPath: string) Result<void,Error>`

*Native function*

**Source:** [std/zip/init.st:17](std/zip/init.st#L17)

---

### `decompressFile(inputPath: string, outputPath: string) Result<void,Error>`

*Native function*

**Source:** [std/zip/init.st:18](std/zip/init.st#L18)

---

### `createArchive(archivePath: string, files: Array<string>) Result<void,Error>`

*Native function*

::: warning Not implemented yet
`zip.createArchive` is declared but has no implementation. Calling it is a compile error.
:::

**Source:** [std/zip/init.st:21](std/zip/init.st#L21)

---

### `extractArchive(archivePath: string, destPath: string) Result<void,Error>`

*Native function*

::: warning Not implemented yet
`zip.extractArchive` is declared but has no implementation. Calling it is a compile error.
:::

**Source:** [std/zip/init.st:22](std/zip/init.st#L22)

---

### `listArchive(archivePath: string) Result<Array<string>,Error>`

*Native function*

::: warning Not implemented yet
`zip.listArchive` is declared but has no implementation. Calling it is a compile error.
:::

**Source:** [std/zip/init.st:23](std/zip/init.st#L23)

---

### `addToArchive(archivePath: string, filePath: string) Result<void,Error>`

*Native function*

::: warning Not implemented yet
`zip.addToArchive` is declared but has no implementation. Calling it is a compile error.
:::

**Source:** [std/zip/init.st:26](std/zip/init.st#L26)

---

### `removeFromArchive(archivePath: string, fileName: string) Result<void,Error>`

*Native function*

::: warning Not implemented yet
`zip.removeFromArchive` is declared but has no implementation. Calling it is a compile error.
:::

**Source:** [std/zip/init.st:27](std/zip/init.st#L27)

---

### `compressString(data: string, outputPath: string) Result<void,Error>`

**Source:** [std/zip/init.st:34](std/zip/init.st#L34)

---

### `decompressToString(inputPath: string) Result<string,Error>`

**Source:** [std/zip/init.st:40](std/zip/init.st#L40)

---

### `compressDirectory(dirPath: string, archivePath: string) Result<void,Error>`

**Source:** [std/zip/init.st:61](std/zip/init.st#L61)

---

### `extractToDirectory(archivePath: string, destPath: string) Result<void,Error>`

**Source:** [std/zip/init.st:83](std/zip/init.st#L83)

---

### `isCompressed(filePath: string) bool`

**Source:** [std/zip/init.st:95](std/zip/init.st#L95)

---

### `getCompressionRatio(originalSize: int, compressedSize: int) double`

**Source:** [std/zip/init.st:101](std/zip/init.st#L101)

---
