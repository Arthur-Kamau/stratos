---
title: regex
---

# Package: regex

## Dependencies

- strings
- convert

## Functions

### `compile(pattern: string) int`

*Native function*

**Source:** [std/regex/init.st:33](std/regex/init.st#L33)

---

### `compileWithFlags(pattern: string, flags: int) int`

*Native function*

**Source:** [std/regex/init.st:34](std/regex/init.st#L34)

---

### `matches(pattern: string, text: string) bool`

*Native function*

**Source:** [std/regex/init.st:35](std/regex/init.st#L35)

---

### `contains(pattern: string, text: string) bool`

*Native function*

**Source:** [std/regex/init.st:36](std/regex/init.st#L36)

---

### `find(pattern: string, text: string) int`

*Native function*

**Source:** [std/regex/init.st:37](std/regex/init.st#L37)

---

### `replace(pattern: string, text: string, replacement: string) string`

*Native function*

**Source:** [std/regex/init.st:38](std/regex/init.st#L38)

---

### `replaceAll(pattern: string, text: string, replacement: string) string`

*Native function*

**Source:** [std/regex/init.st:39](std/regex/init.st#L39)

---

### `split(pattern: string, text: string) array<string>`

*Native function*

**Source:** [std/regex/init.st:40](std/regex/init.st#L40)

---

### `escape(text: string) string`

*Native function*

**Source:** [std/regex/init.st:41](std/regex/init.st#L41)

---

### `groups(pattern: string, text: string) string`

*Native function*

**Source:** [std/regex/init.st:42](std/regex/init.st#L42)

---

### `findAll(pattern: string, text: string) string`

*Native function*

**Source:** [std/regex/init.st:43](std/regex/init.st#L43)

---

### `matchAll(pattern: string, text: string) string`

*Native function*

**Source:** [std/regex/init.st:44](std/regex/init.st#L44)

---

### `extract(pattern: string, text: string) Array<string>`

**Source:** [std/regex/init.st:49](std/regex/init.st#L49)

---

### `replaceFunc(pattern: string, text: string, replacement: string) string`

**Source:** [std/regex/init.st:63](std/regex/init.st#L63)

---

### `matchesAny(patterns: Array<string>, text: string) bool`

**Source:** [std/regex/init.st:68](std/regex/init.st#L68)

---

### `matchesAll(patterns: Array<string>, text: string) bool`

**Source:** [std/regex/init.st:78](std/regex/init.st#L78)

---

### `isEmail(text: string) bool`

**Source:** [std/regex/init.st:130](std/regex/init.st#L130)

---

### `isURL(text: string) bool`

**Source:** [std/regex/init.st:134](std/regex/init.st#L134)

---

### `isIPv4(text: string) bool`

**Source:** [std/regex/init.st:138](std/regex/init.st#L138)

---

### `isPhoneNumber(text: string) bool`

**Source:** [std/regex/init.st:142](std/regex/init.st#L142)

---

### `isDateISO(text: string) bool`

**Source:** [std/regex/init.st:146](std/regex/init.st#L146)

---

### `isInteger(text: string) bool`

**Source:** [std/regex/init.st:150](std/regex/init.st#L150)

---

### `isDecimal(text: string) bool`

**Source:** [std/regex/init.st:154](std/regex/init.st#L154)

---

### `isHexColor(text: string) bool`

**Source:** [std/regex/init.st:158](std/regex/init.st#L158)

---

### `extractEmails(text: string) Array<string>`

**Source:** [std/regex/init.st:167](std/regex/init.st#L167)

---

### `extractURLs(text: string) Array<string>`

**Source:** [std/regex/init.st:172](std/regex/init.st#L172)

---

### `extractNumbers(text: string) Array<string>`

**Source:** [std/regex/init.st:177](std/regex/init.st#L177)

---

### `extractWords(text: string) Array<string>`

**Source:** [std/regex/init.st:182](std/regex/init.st#L182)

---

### `regexRemoveExtraWhitespace(text: string) string`

**Source:** [std/regex/init.st:187](std/regex/init.st#L187)

---

### `normalizeWhitespace(text: string) string`

**Source:** [std/regex/init.st:192](std/regex/init.st#L192)

---

### `stripHTMLTags(text: string) string`

**Source:** [std/regex/init.st:197](std/regex/init.st#L197)

---

### `extractBetween(text: string, start: string, end: string) Array<string>`

**Source:** [std/regex/init.st:202](std/regex/init.st#L202)

---

### `maskSensitive(text: string, pattern: string, maskChar: string) string`

**Source:** [std/regex/init.st:217](std/regex/init.st#L217)

---

### `camelToSnake(text: string) string`

**Source:** [std/regex/init.st:222](std/regex/init.st#L222)

---

### `snakeToCamel(text: string) string`

**Source:** [std/regex/init.st:228](std/regex/init.st#L228)

---

### `findOverlapping(pattern: string, text: string) Array<string>`

**Source:** [std/regex/init.st:237](std/regex/init.st#L237)

---

### `splitLimit(pattern: string, text: string, limit: int) Array<string>`

**Source:** [std/regex/init.st:261](std/regex/init.st#L261)

---

### `findWithInfo(pattern: string, text: string) MatchInfo?`

**Source:** [std/regex/init.st:299](std/regex/init.st#L299)

---

### `isValid(pattern: string) bool`

**Source:** [std/regex/init.st:326](std/regex/init.st#L326)

---

### `quote(text: string) string`

**Source:** [std/regex/init.st:331](std/regex/init.st#L331)

---

### `alternate(patterns: Array<string>) string`

**Source:** [std/regex/init.st:336](std/regex/init.st#L336)

---

### `charClass(chars: string) string`

**Source:** [std/regex/init.st:341](std/regex/init.st#L341)

---

### `negatedCharClass(chars: string) string`

**Source:** [std/regex/init.st:346](std/regex/init.st#L346)

---

### `optional(pattern: string) string`

**Source:** [std/regex/init.st:351](std/regex/init.st#L351)

---

### `oneOrMore(pattern: string) string`

**Source:** [std/regex/init.st:356](std/regex/init.st#L356)

---

### `zeroOrMore(pattern: string) string`

**Source:** [std/regex/init.st:361](std/regex/init.st#L361)

---

### `exactly(pattern: string, n: int) string`

**Source:** [std/regex/init.st:366](std/regex/init.st#L366)

---

### `between(pattern: string, min: int, max: int) string`

**Source:** [std/regex/init.st:371](std/regex/init.st#L371)

---

## Classes

### Class: `Match`

**Properties:**

- `text: string`
- `start: int`
- `end: int`
- `groups: Array<string>`

**Source:** [std/regex/init.st:13](std/regex/init.st#L13)

---

### Class: `Regex`

**Properties:**

- `pattern: string`
- `flags: int`
- `valid: bool`

**Source:** [std/regex/init.st:20](std/regex/init.st#L20)

---

### Class: `MatchInfo`

**Properties:**

- `text: string`
- `start: int`
- `end: int`
- `length: int`

**Source:** [std/regex/init.st:291](std/regex/init.st#L291)

---

## Variables

- `CASE_INSENSITIVE: `

- `MULTILINE: `

- `DOTALL: `

- `EXTENDED: `

- `EMAIL_PATTERN: `

- `URL_PATTERN: `

- `IPV4_PATTERN: `

- `PHONE_PATTERN: `

- `DATE_ISO: `

- `DATE_US: `

- `DATE_EU: `

- `TIME_24H: `

- `HEX_COLOR: `

- `INTEGER: `

- `DECIMAL: `

- `WHITESPACE: `

- `WORD: `
