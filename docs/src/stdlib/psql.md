---
title: psql
---

# Package: psql

## Functions

### `__psql_connect(connectionString: string) any`

*Native function*

**Source:** [std/db/psql/init.st:9](std/db/psql/init.st#L9)

---

### `__psql_close(handle: any) void`

*Native function*

**Source:** [std/db/psql/init.st:10](std/db/psql/init.st#L10)

---

### `__psql_exec(handle: any, sql: string) int`

*Native function*

**Source:** [std/db/psql/init.st:11](std/db/psql/init.st#L11)

---

### `__psql_query(handle: any, sql: string) any`

*Native function*

**Source:** [std/db/psql/init.st:12](std/db/psql/init.st#L12)

---

### `__psql_query_params(handle: any, sql: string, params: array<string>) any`

*Native function*

**Source:** [std/db/psql/init.st:13](std/db/psql/init.st#L13)

---

### `__psql_exec_params(handle: any, sql: string, params: array<string>) int`

*Native function*

**Source:** [std/db/psql/init.st:14](std/db/psql/init.st#L14)

---

### `__psql_prepare(handle: any, name: string, sql: string) bool`

*Native function*

**Source:** [std/db/psql/init.st:15](std/db/psql/init.st#L15)

---

### `__psql_exec_prepared(handle: any, name: string, params: array<string>) any`

*Native function*

**Source:** [std/db/psql/init.st:16](std/db/psql/init.st#L16)

---

### `__psql_begin(handle: any) bool`

*Native function*

**Source:** [std/db/psql/init.st:17](std/db/psql/init.st#L17)

---

### `__psql_commit(handle: any) bool`

*Native function*

**Source:** [std/db/psql/init.st:18](std/db/psql/init.st#L18)

---

### `__psql_rollback(handle: any) bool`

*Native function*

**Source:** [std/db/psql/init.st:19](std/db/psql/init.st#L19)

---

### `__psql_next(resultId: int) bool`

*Native function*

**Source:** [std/db/psql/init.st:20](std/db/psql/init.st#L20)

---

### `__psql_get_int(resultId: int, col: int) int`

*Native function*

**Source:** [std/db/psql/init.st:21](std/db/psql/init.st#L21)

---

### `__psql_get_double(resultId: int, col: int) double`

*Native function*

**Source:** [std/db/psql/init.st:22](std/db/psql/init.st#L22)

---

### `__psql_get_string(resultId: int, col: int) string`

*Native function*

**Source:** [std/db/psql/init.st:23](std/db/psql/init.st#L23)

---

### `__psql_get_bool(resultId: int, col: int) bool`

*Native function*

**Source:** [std/db/psql/init.st:24](std/db/psql/init.st#L24)

---

### `__psql_is_null(resultId: int, col: int) bool`

*Native function*

**Source:** [std/db/psql/init.st:25](std/db/psql/init.st#L25)

---

### `__psql_column_count(resultId: int) int`

*Native function*

**Source:** [std/db/psql/init.st:26](std/db/psql/init.st#L26)

---

### `__psql_column_name(resultId: int, col: int) string`

*Native function*

**Source:** [std/db/psql/init.st:27](std/db/psql/init.st#L27)

---

### `__psql_column_index(resultId: int, name: string) int`

*Native function*

**Source:** [std/db/psql/init.st:28](std/db/psql/init.st#L28)

---

### `__psql_row_count(resultId: int) int`

*Native function*

**Source:** [std/db/psql/init.st:29](std/db/psql/init.st#L29)

---

### `__psql_rows_close(resultId: int) void`

*Native function*

**Source:** [std/db/psql/init.st:30](std/db/psql/init.st#L30)

---

### `__psql_escape_string(handle: any, str: string) string`

*Native function*

**Source:** [std/db/psql/init.st:31](std/db/psql/init.st#L31)

---

### `__psql_escape_identifier(handle: any, str: string) string`

*Native function*

**Source:** [std/db/psql/init.st:32](std/db/psql/init.st#L32)

---

### `__psql_status(handle: any) string`

*Native function*

**Source:** [std/db/psql/init.st:33](std/db/psql/init.st#L33)

---

### `connect(connectionString: string) Connection`

**Source:** [std/db/psql/init.st:256](std/db/psql/init.st#L256)

---

### `connectionString(host: string, port: int, database: string, user: string, password: string) string`

**Source:** [std/db/psql/init.st:266](std/db/psql/init.st#L266)

---

## Classes

### Class: `Rows`

**Properties:**

- `resultId: int`
- `hasRow: bool`

**Methods:**

#### `constructor(id: int) void`

#### `next() bool`

#### `getInt(index: int) int`

#### `getDouble(index: int) double`

#### `getString(index: int) string`

#### `getBool(index: int) bool`

#### `get(columnName: string) string`

#### `isNull(index: int) bool`

#### `columnCount() int`

#### `columnName(index: int) string`

#### `rowCount() int`

#### `close() void`

**Source:** [std/db/psql/init.st:40](std/db/psql/init.st#L40)

---

### Class: `Transaction`

**Properties:**

- `conn: Connection`
- `committed: bool`

**Methods:**

#### `constructor(connection: Connection) void`

#### `commit() void`

#### `rollback() void`

#### `exec(sql: string) int`

#### `execParams(sql: string, params: array<string>) int`

#### `query(sql: string) Rows`

#### `queryParams(sql: string, params: array<string>) Rows`

**Source:** [std/db/psql/init.st:109](std/db/psql/init.st#L109)

---

### Class: `Connection`

**Properties:**

- `handle: any`

**Methods:**

#### `constructor(dbHandle: any) void`

#### `exec(sql: string) int`

#### `execParams(sql: string, params: array<string>) int`

#### `query(sql: string) Rows`

#### `queryParams(sql: string, params: array<string>) Rows`

#### `prepare(name: string, sql: string) bool`

#### `execPrepared(name: string, params: array<string>) Rows`

#### `begin() Transaction`

#### `close() void`

#### `escapeString(str: string) string`

#### `escapeIdentifier(str: string) string`

#### `status() string`

**Source:** [std/db/psql/init.st:156](std/db/psql/init.st#L156)

---
