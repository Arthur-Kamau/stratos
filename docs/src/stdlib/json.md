---
title: json
---

# Package: json

## Dependencies

- io
- strings

## Functions

### `jsonParse(json: string) Result<JsonValue,Error>`

*Native function*

**Source:** [std/encoding/json/init.st:70](std/encoding/json/init.st#L70)

---

### `jsonValid(json: string) bool`

*Native function*

**Source:** [std/encoding/json/init.st:71](std/encoding/json/init.st#L71)

---

### `parseFile(path: string) Result<JsonValue,Error>`

*Native function*

**Source:** [std/encoding/json/init.st:72](std/encoding/json/init.st#L72)

---

### `jsonStringify(value: any) string`

*Native function*

**Source:** [std/encoding/json/init.st:75](std/encoding/json/init.st#L75)

---

### `jsonStringifyPretty(value: any, indent: string) string`

*Native function*

**Source:** [std/encoding/json/init.st:76](std/encoding/json/init.st#L76)

---

### `jsonUnmarshal(json: string, prototype: any) any`

*Native function*

**Source:** [std/encoding/json/init.st:77](std/encoding/json/init.st#L77)

---

### `writeToFile(value: JsonValue, path: string) Result<void,Error>`

*Native function*

**Source:** [std/encoding/json/init.st:78](std/encoding/json/init.st#L78)

---

### `jsonNull() JsonValue`

*Native function*

**Source:** [std/encoding/json/init.st:81](std/encoding/json/init.st#L81)

---

### `jsonBool(value: bool) JsonValue`

*Native function*

**Source:** [std/encoding/json/init.st:82](std/encoding/json/init.st#L82)

---

### `jsonNumber(value: double) JsonValue`

*Native function*

**Source:** [std/encoding/json/init.st:83](std/encoding/json/init.st#L83)

---

### `jsonNumberInt(value: int) JsonValue`

*Native function*

**Source:** [std/encoding/json/init.st:84](std/encoding/json/init.st#L84)

---

### `jsonString(value: string) JsonValue`

*Native function*

**Source:** [std/encoding/json/init.st:85](std/encoding/json/init.st#L85)

---

### `jsonArray(values: Array<JsonValue>) JsonValue`

*Native function*

**Source:** [std/encoding/json/init.st:86](std/encoding/json/init.st#L86)

---

### `jsonObject(entries: any) JsonValue`

*Native function*

**Source:** [std/encoding/json/init.st:87](std/encoding/json/init.st#L87)

---

### `newEncoder(indent: string, sortKeys: bool) JsonEncoder`

*Native function*

::: warning Not implemented yet
`json.newEncoder` is declared but has no implementation. Calling it is a compile error.
:::

**Source:** [std/encoding/json/init.st:90](std/encoding/json/init.st#L90)

---

### `newDecoder(allowComments: bool, allowTrailingCommas: bool) JsonDecoder`

*Native function*

::: warning Not implemented yet
`json.newDecoder` is declared but has no implementation. Calling it is a compile error.
:::

**Source:** [std/encoding/json/init.st:91](std/encoding/json/init.st#L91)

---

### `quickParse(json: string) Result<JsonValue,Error>`

**Source:** [std/encoding/json/init.st:98](std/encoding/json/init.st#L98)

---

### `quickStringify(value: JsonValue) string`

**Source:** [std/encoding/json/init.st:103](std/encoding/json/init.st#L103)

---

### `jsonMarshal(obj: any) string`

**Source:** [std/encoding/json/init.st:108](std/encoding/json/init.st#L108)

---

### `validate(json: string) bool`

**Source:** [std/encoding/json/init.st:140](std/encoding/json/init.st#L140)

---

### `pretty(json: JsonValue) string`

**Source:** [std/encoding/json/init.st:145](std/encoding/json/init.st#L145)

---

### `minify(json: string) string`

**Source:** [std/encoding/json/init.st:150](std/encoding/json/init.st#L150)

---

## Classes

### Class: `JsonValue`

**Properties:**

- `type: JsonType`
- `boolValue: bool`
- `numberValue: double`
- `stringValue: string`
- `arrayValue: Array<JsonValue>`
- `objectValue: Map<string,JsonValue>`

**Methods:**

#### `isNull() bool`

#### `isBool() bool`

#### `isNumber() bool`

#### `isString() bool`

#### `isArray() bool`

#### `isObject() bool`

#### `asBool() bool`

#### `asNumber() double`

#### `asString() string`

#### `asArray() Array<JsonValue>`

#### `asObject() Map<string,JsonValue>`

#### `get(key: string) JsonValue?`

#### `getAt(index: int) JsonValue?`

**Source:** [std/encoding/json/init.st:22](std/encoding/json/init.st#L22)

---

### Class: `JsonEncoder`

**Properties:**

- `indent: string`
- `sortKeys: bool`

**Methods:**

#### `encode(value: JsonValue) string`

#### `encodeToFile(value: JsonValue, path: string) Result<void,Error>`

**Source:** [std/encoding/json/init.st:47](std/encoding/json/init.st#L47)

---

### Class: `JsonDecoder`

**Properties:**

- `allowComments: bool`
- `allowTrailingCommas: bool`

**Methods:**

#### `decode(json: string) Result<JsonValue,Error>`

#### `decodeFromFile(path: string) Result<JsonValue,Error>`

**Source:** [std/encoding/json/init.st:55](std/encoding/json/init.st#L55)

---

## Enums

### Enum: `JsonType`

**Variants:**

- `NULL`
- `BOOLEAN`
- `NUMBER`
- `STRING`
- `ARRAY`
- `OBJECT`


---
