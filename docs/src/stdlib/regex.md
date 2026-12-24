---
title: regex
---

# Package: regex

## Dependencies

- strings
- convert

## Functions

### `extract(pattern: string, text: string) Array<string>`

**Source:** [std/regex/init.st:35](std/regex/init.st#L35)

---

### `replaceFunc(pattern: string, text: string, replacement: string) string`

**Source:** [std/regex/init.st:49](std/regex/init.st#L49)

---

### `matchesAny(patterns: Array<string>, text: string) bool`

**Source:** [std/regex/init.st:54](std/regex/init.st#L54)

---

### `matchesAll(patterns: Array<string>, text: string) bool`

**Source:** [std/regex/init.st:64](std/regex/init.st#L64)

---

### `isEmail(text: string) bool`

**Source:** [std/regex/init.st:116](std/regex/init.st#L116)

---

### `isURL(text: string) bool`

**Source:** [std/regex/init.st:120](std/regex/init.st#L120)

---

### `isIPv4(text: string) bool`

**Source:** [std/regex/init.st:124](std/regex/init.st#L124)

---

### `isPhoneNumber(text: string) bool`

**Source:** [std/regex/init.st:128](std/regex/init.st#L128)

---

### `isDateISO(text: string) bool`

**Source:** [std/regex/init.st:132](std/regex/init.st#L132)

---

### `isInteger(text: string) bool`

**Source:** [std/regex/init.st:136](std/regex/init.st#L136)

---

### `isDecimal(text: string) bool`

**Source:** [std/regex/init.st:140](std/regex/init.st#L140)

---

### `isHexColor(text: string) bool`

**Source:** [std/regex/init.st:144](std/regex/init.st#L144)

---

### `extractEmails(text: string) Array<string>`

**Source:** [std/regex/init.st:153](std/regex/init.st#L153)

---

### `extractURLs(text: string) Array<string>`

**Source:** [std/regex/init.st:158](std/regex/init.st#L158)

---

### `extractNumbers(text: string) Array<string>`

**Source:** [std/regex/init.st:163](std/regex/init.st#L163)

---

### `extractWords(text: string) Array<string>`

**Source:** [std/regex/init.st:168](std/regex/init.st#L168)

---

### `regexRemoveExtraWhitespace(text: string) string`

**Source:** [std/regex/init.st:173](std/regex/init.st#L173)

---

### `normalizeWhitespace(text: string) string`

**Source:** [std/regex/init.st:178](std/regex/init.st#L178)

---

### `stripHTMLTags(text: string) string`

**Source:** [std/regex/init.st:183](std/regex/init.st#L183)

---

### `extractBetween(text: string, start: string, end: string) Array<string>`

**Source:** [std/regex/init.st:188](std/regex/init.st#L188)

---

### `maskSensitive(text: string, pattern: string, maskChar: string) string`

**Source:** [std/regex/init.st:203](std/regex/init.st#L203)

---

### `camelToSnake(text: string) string`

**Source:** [std/regex/init.st:208](std/regex/init.st#L208)

---

### `snakeToCamel(text: string) string`

**Source:** [std/regex/init.st:214](std/regex/init.st#L214)

---

### `findOverlapping(pattern: string, text: string) Array<string>`

**Source:** [std/regex/init.st:223](std/regex/init.st#L223)

---

### `splitLimit(pattern: string, text: string, limit: int) Array<string>`

**Source:** [std/regex/init.st:247](std/regex/init.st#L247)

---

### `findWithInfo(pattern: string, text: string) MatchInfo?`

**Source:** [std/regex/init.st:285](std/regex/init.st#L285)

---

### `isValid(pattern: string) bool`

**Source:** [std/regex/init.st:312](std/regex/init.st#L312)

---

### `quote(text: string) string`

**Source:** [std/regex/init.st:317](std/regex/init.st#L317)

---

### `alternate(patterns: Array<string>) string`

**Source:** [std/regex/init.st:322](std/regex/init.st#L322)

---

### `charClass(chars: string) string`

**Source:** [std/regex/init.st:327](std/regex/init.st#L327)

---

### `negatedCharClass(chars: string) string`

**Source:** [std/regex/init.st:332](std/regex/init.st#L332)

---

### `optional(pattern: string) string`

**Source:** [std/regex/init.st:337](std/regex/init.st#L337)

---

### `oneOrMore(pattern: string) string`

**Source:** [std/regex/init.st:342](std/regex/init.st#L342)

---

### `zeroOrMore(pattern: string) string`

**Source:** [std/regex/init.st:347](std/regex/init.st#L347)

---

### `exactly(pattern: string, n: int) string`

**Source:** [std/regex/init.st:352](std/regex/init.st#L352)

---

### `between(pattern: string, min: int, max: int) string`

**Source:** [std/regex/init.st:357](std/regex/init.st#L357)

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

**Source:** [std/regex/init.st:277](std/regex/init.st#L277)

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
