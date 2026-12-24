---
title: csv
---

# Package: csv

## Dependencies

- math
- collections
- json
- io

## Functions

### `parse(csv: string) Result<Array<Array<string>>,Error>`

*Native function*

**Source:** [std/encoding/csv/init.st:39](std/encoding/csv/init.st#L39)

---

### `stringify(records: Array<Array<string>>) string`

*Native function*

**Source:** [std/encoding/csv/init.st:40](std/encoding/csv/init.st#L40)

---

### `newReader(delimiter: string) Reader`

*Native function*

::: warning Not implemented yet
`csv.newReader` is declared but has no implementation. Calling it is a compile error.
:::

**Source:** [std/encoding/csv/init.st:43](std/encoding/csv/init.st#L43)

---

### `newWriter(delimiter: string) Writer`

*Native function*

::: warning Not implemented yet
`csv.newWriter` is declared but has no implementation. Calling it is a compile error.
:::

**Source:** [std/encoding/csv/init.st:44](std/encoding/csv/init.st#L44)

---

### `parseFile(path: string) Result<Array<Array<string>>,Error>`

*Native function*

**Source:** [std/encoding/csv/init.st:47](std/encoding/csv/init.st#L47)

---

### `writeFile(path: string, records: Array<Array<string>>) Result<void,Error>`

*Native function*

**Source:** [std/encoding/csv/init.st:48](std/encoding/csv/init.st#L48)

---

### `parseWithHeaders(csv: string) Result<Array<Map<string,string>>,Error>`

**Source:** [std/encoding/csv/init.st:55](std/encoding/csv/init.st#L55)

---

### `stringifyWithHeaders(headers: Array<string>, records: Array<Map<string,string>>) string`

**Source:** [std/encoding/csv/init.st:99](std/encoding/csv/init.st#L99)

---

### `parseTSV(tsv: string) Result<Array<Array<string>>,Error>`

**Source:** [std/encoding/csv/init.st:119](std/encoding/csv/init.st#L119)

---

### `stringifyTSV(records: Array<Array<string>>) string`

**Source:** [std/encoding/csv/init.st:125](std/encoding/csv/init.st#L125)

---

### `parseWithDelimiter(text: string, delimiter: string) Result<Array<Array<string>>,Error>`

**Source:** [std/encoding/csv/init.st:131](std/encoding/csv/init.st#L131)

---

### `getColumn(records: Array<Array<string>>, columnIndex: int) Array<string>`

**Source:** [std/encoding/csv/init.st:137](std/encoding/csv/init.st#L137)

---

### `getColumnByName(csv: string, columnName: string) Result<Array<string>,Error>`

**Source:** [std/encoding/csv/init.st:150](std/encoding/csv/init.st#L150)

---

### `filterRows(records: Array<Array<string>>, predicate: Function<Array<string>,bool>) Array<Array<string>>`

**Source:** [std/encoding/csv/init.st:176](std/encoding/csv/init.st#L176)

---

### `mapRows(records: Array<Array<string>>, mapper: Function<Array<string>,Array<string>>) Array<Array<string>>`

**Source:** [std/encoding/csv/init.st:189](std/encoding/csv/init.st#L189)

---

### `transpose(records: Array<Array<string>>) Array<Array<string>>`

**Source:** [std/encoding/csv/init.st:200](std/encoding/csv/init.st#L200)

---

### `mergeByColumns(records1: Array<Array<string>>, records2: Array<Array<string>>) Array<Array<string>>`

**Source:** [std/encoding/csv/init.st:224](std/encoding/csv/init.st#L224)

---

### `toJSON(csv: string) Result<json.JsonValue,Error>`

**Source:** [std/encoding/csv/init.st:250](std/encoding/csv/init.st#L250)

---

### `fromJSON(jsonData: json.JsonValue) Result<string,Error>`

**Source:** [std/encoding/csv/init.st:281](std/encoding/csv/init.st#L281)

---

## Classes

### Class: `Reader`

**Properties:**

- `delimiter: string`
- `comment: string`
- `lazyQuotes: bool`
- `trimLeadingSpace: bool`
- `fieldsPerRecord: int`

**Methods:**

#### `read(input: string) Result<Array<Array<string>>,Error>`

#### `readRecord(line: string) Result<Array<string>,Error>`

**Source:** [std/encoding/csv/init.st:15](std/encoding/csv/init.st#L15)

---

### Class: `Writer`

**Properties:**

- `delimiter: string`
- `useCRLF: bool`

**Methods:**

#### `write(records: Array<Array<string>>) string`

#### `writeRecord(record: Array<string>) string`

**Source:** [std/encoding/csv/init.st:26](std/encoding/csv/init.st#L26)

---
