---
title: mysql
---

# Package: mysql

## Functions

### `__mysql_connect(host: string, user: string, password: string, database: string, port: int) any`

*Native function*

**Source:** [std/db/mysql/init.st:9](std/db/mysql/init.st#L9)

---

### `__mysql_close(handle: any) void`

*Native function*

**Source:** [std/db/mysql/init.st:10](std/db/mysql/init.st#L10)

---

### `__mysql_exec(handle: any, sql: string) int`

*Native function*

**Source:** [std/db/mysql/init.st:11](std/db/mysql/init.st#L11)

---

### `__mysql_query(handle: any, sql: string) int`

*Native function*

**Source:** [std/db/mysql/init.st:12](std/db/mysql/init.st#L12)

---

### `__mysql_prepare(handle: any, sql: string) any`

*Native function*

**Source:** [std/db/mysql/init.st:13](std/db/mysql/init.st#L13)

---

### `__mysql_stmt_close(handle: any) void`

*Native function*

**Source:** [std/db/mysql/init.st:14](std/db/mysql/init.st#L14)

---

### `__mysql_begin(handle: any) bool`

*Native function*

**Source:** [std/db/mysql/init.st:15](std/db/mysql/init.st#L15)

---

### `__mysql_commit(handle: any) bool`

*Native function*

**Source:** [std/db/mysql/init.st:16](std/db/mysql/init.st#L16)

---

### `__mysql_rollback(handle: any) bool`

*Native function*

**Source:** [std/db/mysql/init.st:17](std/db/mysql/init.st#L17)

---

### `__mysql_next(resultId: int) bool`

*Native function*

**Source:** [std/db/mysql/init.st:18](std/db/mysql/init.st#L18)

---

### `__mysql_get_int(resultId: int, col: int) int`

*Native function*

**Source:** [std/db/mysql/init.st:19](std/db/mysql/init.st#L19)

---

### `__mysql_get_double(resultId: int, col: int) double`

*Native function*

**Source:** [std/db/mysql/init.st:20](std/db/mysql/init.st#L20)

---

### `__mysql_get_string(resultId: int, col: int) string`

*Native function*

**Source:** [std/db/mysql/init.st:21](std/db/mysql/init.st#L21)

---

### `__mysql_get_bool(resultId: int, col: int) bool`

*Native function*

**Source:** [std/db/mysql/init.st:22](std/db/mysql/init.st#L22)

---

### `__mysql_is_null(resultId: int, col: int) bool`

*Native function*

**Source:** [std/db/mysql/init.st:23](std/db/mysql/init.st#L23)

---

### `__mysql_column_count(resultId: int) int`

*Native function*

**Source:** [std/db/mysql/init.st:24](std/db/mysql/init.st#L24)

---

### `__mysql_column_name(resultId: int, col: int) string`

*Native function*

**Source:** [std/db/mysql/init.st:25](std/db/mysql/init.st#L25)

---

### `__mysql_rows_close(resultId: int) void`

*Native function*

**Source:** [std/db/mysql/init.st:26](std/db/mysql/init.st#L26)

---

### `__mysql_last_insert_id(handle: any) int`

*Native function*

**Source:** [std/db/mysql/init.st:27](std/db/mysql/init.st#L27)

---

### `__mysql_escape_string(handle: any, str: string) string`

*Native function*

**Source:** [std/db/mysql/init.st:28](std/db/mysql/init.st#L28)

---

### `connect(host: string, user: string, password: string, database: string, port: int) Connection`

**Source:** [std/db/mysql/init.st:212](std/db/mysql/init.st#L212)

---

### `connectDefault(host: string, user: string, password: string, database: string) Connection`

**Source:** [std/db/mysql/init.st:218](std/db/mysql/init.st#L218)

---

### `connectLocal(user: string, password: string, database: string) Connection`

**Source:** [std/db/mysql/init.st:223](std/db/mysql/init.st#L223)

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

#### `isNull(index: int) bool`

#### `columnCount() int`

#### `columnName(index: int) string`

#### `close() void`

**Source:** [std/db/mysql/init.st:35](std/db/mysql/init.st#L35)

---

### Class: `Statement`

**Properties:**

- `handle: any`

**Methods:**

#### `constructor(stmtHandle: any) void`

#### `close() void`

**Source:** [std/db/mysql/init.st:93](std/db/mysql/init.st#L93)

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

#### `query(sql: string) Rows`

**Source:** [std/db/mysql/init.st:107](std/db/mysql/init.st#L107)

---

### Class: `Connection`

**Properties:**

- `handle: any`

**Methods:**

#### `constructor(dbHandle: any) void`

#### `exec(sql: string) int`

#### `query(sql: string) Rows`

#### `prepare(sql: string) Statement`

#### `begin() Transaction`

#### `close() void`

#### `lastInsertId() int`

#### `escapeString(str: string) string`

**Source:** [std/db/mysql/init.st:144](std/db/mysql/init.st#L144)

---
