---
title: strings
---

# Package: strings

## Functions

### `length(s: string) int`

*Native function*

**Source:** [std/strings/init.st:11](std/strings/init.st#L11)

---

### `isEmpty(s: string) bool`

*Native function*

**Source:** [std/strings/init.st:12](std/strings/init.st#L12)

---

### `contains(haystack: string, needle: string) bool`

*Native function*

**Source:** [std/strings/init.st:13](std/strings/init.st#L13)

---

### `startsWith(s: string, prefix: string) bool`

*Native function*

**Source:** [std/strings/init.st:14](std/strings/init.st#L14)

---

### `endsWith(s: string, suffix: string) bool`

*Native function*

**Source:** [std/strings/init.st:15](std/strings/init.st#L15)

---

### `indexOf(s: string, substr: string) int`

*Native function*

**Source:** [std/strings/init.st:16](std/strings/init.st#L16)

---

### `substring(s: string, start: int, end: int) string`

*Native function*

**Source:** [std/strings/init.st:17](std/strings/init.st#L17)

---

### `charAt(s: string, index: int) string`

*Native function*

**Source:** [std/strings/init.st:18](std/strings/init.st#L18)

---

### `toUpper(s: string) string`

*Native function*

**Source:** [std/strings/init.st:21](std/strings/init.st#L21)

---

### `toLower(s: string) string`

*Native function*

**Source:** [std/strings/init.st:22](std/strings/init.st#L22)

---

### `trim(s: string) string`

*Native function*

**Source:** [std/strings/init.st:25](std/strings/init.st#L25)

---

### `split(s: string, delimiter: string) Array<string>`

*Native function*

**Source:** [std/strings/init.st:26](std/strings/init.st#L26)

---

### `replace(s: string, old: string, new: string) string`

*Native function*

**Source:** [std/strings/init.st:27](std/strings/init.st#L27)

---

### `replaceFirst(s: string, old: string, new: string) string`

*Native function*

**Source:** [std/strings/init.st:28](std/strings/init.st#L28)

---

### `charCodeAt(s: string, index: int) int`

*Native function*

**Source:** [std/strings/init.st:29](std/strings/init.st#L29)

---

### `codePointAt(s: string, index: int) int`

*Native function*

**Source:** [std/strings/init.st:30](std/strings/init.st#L30)

---

### `replaceAll(s: string, old: string, new: string) string`

*Native function*

**Source:** [std/strings/init.st:31](std/strings/init.st#L31)

---

### `repeat(s: string, count: int) string`

*Native function*

**Source:** [std/strings/init.st:32](std/strings/init.st#L32)

---

### `toInt(s: string) int`

*Native function*

**Source:** [std/strings/init.st:35](std/strings/init.st#L35)

---

### `toDouble(s: string) double`

*Native function*

**Source:** [std/strings/init.st:36](std/strings/init.st#L36)

---

### `toBytes(s: string) Array<byte>`

*Native function*

**Source:** [std/strings/init.st:37](std/strings/init.st#L37)

---

### `fromBytes(bytes: Array<byte>) string`

*Native function*

**Source:** [std/strings/init.st:38](std/strings/init.st#L38)

---

### `isDigit(s: string) bool`

**Source:** [std/strings/init.st:45](std/strings/init.st#L45)

---

### `isAlpha(s: string) bool`

**Source:** [std/strings/init.st:61](std/strings/init.st#L61)

---

### `isAlphaNumeric(s: string) bool`

**Source:** [std/strings/init.st:78](std/strings/init.st#L78)

---

### `capitalize(s: string) string`

**Source:** [std/strings/init.st:92](std/strings/init.st#L92)

---

### `uncapitalize(s: string) string`

**Source:** [std/strings/init.st:103](std/strings/init.st#L103)

---

### `toCamelCase(s: string) string`

**Source:** [std/strings/init.st:114](std/strings/init.st#L114)

---

### `toPascalCase(s: string) string`

**Source:** [std/strings/init.st:130](std/strings/init.st#L130)

---

### `toSnakeCase(s: string) string`

**Source:** [std/strings/init.st:142](std/strings/init.st#L142)

---

### `toKebabCase(s: string) string`

**Source:** [std/strings/init.st:158](std/strings/init.st#L158)

---

### `truncate(s: string, maxLength: int, suffix: string) string`

**Source:** [std/strings/init.st:174](std/strings/init.st#L174)

---

### `removeWhitespace(s: string) string`

**Source:** [std/strings/init.st:184](std/strings/init.st#L184)

---

### `wordCount(s: string) int`

**Source:** [std/strings/init.st:189](std/strings/init.st#L189)

---

### `lines(s: string) Array<string>`

**Source:** [std/strings/init.st:210](std/strings/init.st#L210)

---

### `indent(s: string, spaces: int) string`

**Source:** [std/strings/init.st:215](std/strings/init.st#L215)

---

### `center(s: string, width: int, fill: string) string`

**Source:** [std/strings/init.st:231](std/strings/init.st#L231)

---

### `commonPrefix(strings_array: Array<string>) string`

**Source:** [std/strings/init.st:245](std/strings/init.st#L245)

---

### `sprintf(format: string, args: Array<string>) string`

**Source:** [std/strings/init.st:285](std/strings/init.st#L285)

---
