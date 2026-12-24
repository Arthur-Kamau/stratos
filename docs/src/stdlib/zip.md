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

**Source:** [std/zip/init.st:21](std/zip/init.st#L21)

---

### `extractArchive(archivePath: string, destPath: string) Result<void,Error>`

*Native function*

**Source:** [std/zip/init.st:22](std/zip/init.st#L22)

---

### `listArchive(archivePath: string) Result<Array<string>,Error>`

*Native function*

**Source:** [std/zip/init.st:23](std/zip/init.st#L23)

---

### `addToArchive(archivePath: string, filePath: string) Result<void,Error>`

*Native function*

**Source:** [std/zip/init.st:26](std/zip/init.st#L26)

---

### `removeFromArchive(archivePath: string, fileName: string) Result<void,Error>`

*Native function*

**Source:** [std/zip/init.st:27](std/zip/init.st#L27)

---

### `archiveDirectory(dirPath: string, archivePath: string) Result<void,Error>`

*Native function*

**Source:** [std/zip/init.st:30](std/zip/init.st#L30)

---

### `compressString(data: string, outputPath: string) Result<void,Error>`

**Source:** [std/zip/init.st:37](std/zip/init.st#L37)

---

### `decompressToString(inputPath: string) Result<string,Error>`

**Source:** [std/zip/init.st:43](std/zip/init.st#L43)

---

### `compressDirectory(dirPath: string, archivePath: string) Result<void,Error>`

**Source:** [std/zip/init.st:64](std/zip/init.st#L64)

---

### `extractToDirectory(archivePath: string, destPath: string) Result<void,Error>`

**Source:** [std/zip/init.st:69](std/zip/init.st#L69)

---

### `isCompressed(filePath: string) bool`

**Source:** [std/zip/init.st:81](std/zip/init.st#L81)

---

### `getCompressionRatio(originalSize: int, compressedSize: int) double`

**Source:** [std/zip/init.st:87](std/zip/init.st#L87)

---
