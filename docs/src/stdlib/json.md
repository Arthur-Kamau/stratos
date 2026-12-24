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

### `getStringPath(value: JsonValue, path: string) string`

*Native function*

**Source:** [std/encoding/json/init.st:78](std/encoding/json/init.st#L78)

---

### `writeToFile(value: JsonValue, path: string) Result<void,Error>`

*Native function*

**Source:** [std/encoding/json/init.st:79](std/encoding/json/init.st#L79)

---

### `jsonNull() JsonValue`

*Native function*

**Source:** [std/encoding/json/init.st:82](std/encoding/json/init.st#L82)

---

### `jsonBool(value: bool) JsonValue`

*Native function*

**Source:** [std/encoding/json/init.st:83](std/encoding/json/init.st#L83)

---

### `jsonNumber(value: double) JsonValue`

*Native function*

**Source:** [std/encoding/json/init.st:84](std/encoding/json/init.st#L84)

---

### `jsonNumberInt(value: int) JsonValue`

*Native function*

**Source:** [std/encoding/json/init.st:85](std/encoding/json/init.st#L85)

---

### `jsonString(value: string) JsonValue`

*Native function*

**Source:** [std/encoding/json/init.st:86](std/encoding/json/init.st#L86)

---

### `jsonArray(values: Array<JsonValue>) JsonValue`

*Native function*

**Source:** [std/encoding/json/init.st:87](std/encoding/json/init.st#L87)

---

### `jsonObject(entries: any) JsonValue`

*Native function*

**Source:** [std/encoding/json/init.st:88](std/encoding/json/init.st#L88)

---

### `newEncoder(indent: string, sortKeys: bool) JsonEncoder`

*Native function*

**Source:** [std/encoding/json/init.st:91](std/encoding/json/init.st#L91)

---

### `newDecoder(allowComments: bool, allowTrailingCommas: bool) JsonDecoder`

*Native function*

**Source:** [std/encoding/json/init.st:92](std/encoding/json/init.st#L92)

---

### `quickParse(json: string) Result<JsonValue,Error>`

**Source:** [std/encoding/json/init.st:99](std/encoding/json/init.st#L99)

---

### `quickStringify(value: JsonValue) string`

**Source:** [std/encoding/json/init.st:104](std/encoding/json/init.st#L104)

---

### `jsonMarshal(obj: any) string`

**Source:** [std/encoding/json/init.st:109](std/encoding/json/init.st#L109)

---

### `validate(json: string) bool`

**Source:** [std/encoding/json/init.st:141](std/encoding/json/init.st#L141)

---

### `pretty(json: JsonValue) string`

**Source:** [std/encoding/json/init.st:146](std/encoding/json/init.st#L146)

---

### `minify(json: string) string`

**Source:** [std/encoding/json/init.st:151](std/encoding/json/init.st#L151)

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
