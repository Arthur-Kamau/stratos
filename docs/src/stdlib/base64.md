---
title: base64
---

# Package: base64

## Dependencies

- io
- strings
- math

## Functions

### `encode(data: Array<byte>) string`

*Native function*

**Source:** [std/encoding/base64/init.st:25](std/encoding/base64/init.st#L25)

---

### `decode(encoded: string) Result<Array<byte>,Error>`

*Native function*

**Source:** [std/encoding/base64/init.st:26](std/encoding/base64/init.st#L26)

---

### `encodeString(s: string) string`

*Native function*

**Source:** [std/encoding/base64/init.st:29](std/encoding/base64/init.st#L29)

---

### `decodeString(encoded: string) Result<string,Error>`

*Native function*

**Source:** [std/encoding/base64/init.st:30](std/encoding/base64/init.st#L30)

---

### `encodeWith(data: Array<byte>, encoding: Encoding) string`

*Native function*

**Source:** [std/encoding/base64/init.st:33](std/encoding/base64/init.st#L33)

---

### `decodeWith(encoded: string, encoding: Encoding) Result<Array<byte>,Error>`

*Native function*

**Source:** [std/encoding/base64/init.st:34](std/encoding/base64/init.st#L34)

---

### `encodeURL(data: Array<byte>) string`

*Native function*

**Source:** [std/encoding/base64/init.st:37](std/encoding/base64/init.st#L37)

---

### `decodeURL(encoded: string) Result<Array<byte>,Error>`

*Native function*

**Source:** [std/encoding/base64/init.st:38](std/encoding/base64/init.st#L38)

---

### `encodeNoPad(data: Array<byte>) string`

*Native function*

**Source:** [std/encoding/base64/init.st:41](std/encoding/base64/init.st#L41)

---

### `decodeNoPad(encoded: string) Result<Array<byte>,Error>`

*Native function*

**Source:** [std/encoding/base64/init.st:42](std/encoding/base64/init.st#L42)

---

### `quickEncode(s: string) string`

**Source:** [std/encoding/base64/init.st:49](std/encoding/base64/init.st#L49)

---

### `quickDecode(encoded: string) string`

**Source:** [std/encoding/base64/init.st:54](std/encoding/base64/init.st#L54)

---

### `encodeFile(path: string) Result<string,Error>`

**Source:** [std/encoding/base64/init.st:63](std/encoding/base64/init.st#L63)

---

### `decodeToFile(encoded: string, path: string) Result<bool,Error>`

**Source:** [std/encoding/base64/init.st:74](std/encoding/base64/init.st#L74)

---

### `encodeMultiline(data: Array<byte>, lineLength: int) string`

**Source:** [std/encoding/base64/init.st:85](std/encoding/base64/init.st#L85)

---

### `decodeMultiline(encoded: string) Result<Array<byte>,Error>`

**Source:** [std/encoding/base64/init.st:107](std/encoding/base64/init.st#L107)

---

### `isValid(encoded: string) bool`

**Source:** [std/encoding/base64/init.st:113](std/encoding/base64/init.st#L113)

---

### `decodedSize(encoded: string) int`

**Source:** [std/encoding/base64/init.st:119](std/encoding/base64/init.st#L119)

---

### `encodedSize(dataLength: int) int`

**Source:** [std/encoding/base64/init.st:134](std/encoding/base64/init.st#L134)

---

## Enums

### Enum: `Encoding`

**Variants:**

- `STANDARD`
- `URL_SAFE`
- `NO_PADDING`


---
