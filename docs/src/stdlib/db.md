---
title: db
---

# Package: db

## Functions

### `__sqlite_open(path: string) any`

*Native function*

**Source:** [std/db/init.st:9](std/db/init.st#L9)

---

### `__sqlite_close(handle: any) void`

*Native function*

**Source:** [std/db/init.st:10](std/db/init.st#L10)

---

### `__sqlite_exec(handle: any, sql: string) int`

*Native function*

**Source:** [std/db/init.st:11](std/db/init.st#L11)

---

### `__sqlite_query(handle: any, sql: string) any`

*Native function*

**Source:** [std/db/init.st:12](std/db/init.st#L12)

---

### `__sqlite_prepare(handle: any, sql: string) any`

*Native function*

**Source:** [std/db/init.st:13](std/db/init.st#L13)

---

### `__sqlite_bind(handle: any, index: int, value: any) void`

*Native function*

**Source:** [std/db/init.st:14](std/db/init.st#L14)

---

### `__sqlite_bind_int(handle: any, index: int, value: int) void`

*Native function*

**Source:** [std/db/init.st:15](std/db/init.st#L15)

---

### `__sqlite_bind_double(handle: any, index: int, value: double) void`

*Native function*

**Source:** [std/db/init.st:16](std/db/init.st#L16)

---

### `__sqlite_bind_string(handle: any, index: int, value: string) void`

*Native function*

**Source:** [std/db/init.st:17](std/db/init.st#L17)

---

### `__sqlite_bind_null(handle: any, index: int) void`

*Native function*

**Source:** [std/db/init.st:18](std/db/init.st#L18)

---

### `__sqlite_stmt_exec(handle: any) int`

*Native function*

**Source:** [std/db/init.st:19](std/db/init.st#L19)

---

### `__sqlite_stmt_reset(handle: any) void`

*Native function*

**Source:** [std/db/init.st:20](std/db/init.st#L20)

---

### `__sqlite_stmt_close(handle: any) void`

*Native function*

**Source:** [std/db/init.st:21](std/db/init.st#L21)

---

### `__sqlite_step(handle: any) bool`

*Native function*

**Source:** [std/db/init.st:22](std/db/init.st#L22)

---

### `__sqlite_column_int(handle: any, index: int) int`

*Native function*

**Source:** [std/db/init.st:23](std/db/init.st#L23)

---

### `__sqlite_column_double(handle: any, index: int) double`

*Native function*

**Source:** [std/db/init.st:24](std/db/init.st#L24)

---

### `__sqlite_column_string(handle: any, index: int) string`

*Native function*

**Source:** [std/db/init.st:25](std/db/init.st#L25)

---

### `__sqlite_column_index(handle: any, name: string) int`

*Native function*

**Source:** [std/db/init.st:26](std/db/init.st#L26)

---

### `__sqlite_column_is_null(handle: any, index: int) bool`

*Native function*

**Source:** [std/db/init.st:27](std/db/init.st#L27)

---

### `__sqlite_column_count(handle: any) int`

*Native function*

**Source:** [std/db/init.st:28](std/db/init.st#L28)

---

### `__sqlite_column_name(handle: any, index: int) string`

*Native function*

**Source:** [std/db/init.st:29](std/db/init.st#L29)

---

### `__sqlite_rows_close(handle: any) void`

*Native function*

**Source:** [std/db/init.st:30](std/db/init.st#L30)

---

### `__sqlite_last_insert_id(handle: any) int`

*Native function*

**Source:** [std/db/init.st:31](std/db/init.st#L31)

---

### `__sqlite_changes(handle: any) int`

*Native function*

**Source:** [std/db/init.st:32](std/db/init.st#L32)

---

### `open(path: string) Database`

**Source:** [std/db/init.st:263](std/db/init.st#L263)

---

## Classes

### Class: `Rows`

**Properties:**

- `handle: any`
- `hasRow: bool`

**Methods:**

#### `constructor(stmtHandle: any) void`

#### `next() bool`

#### `getInt(index: int) int`

#### `getDouble(index: int) double`

#### `getString(index: int) string`

#### `get(columnName: string) string`

#### `isNull(index: int) bool`

#### `columnCount() int`

#### `columnName(index: int) string`

#### `close() void`

**Source:** [std/db/init.st:39](std/db/init.st#L39)

---

### Class: `Statement`

**Properties:**

- `handle: any`

**Methods:**

#### `constructor(stmtHandle: any) void`

#### `bind(index: int, value: any) void`

#### `bindInt(index: int, value: int) void`

#### `bindDouble(index: int, value: double) void`

#### `bindString(index: int, value: string) void`

#### `bindNull(index: int) void`

#### `execute() int`

#### `query() Rows`

#### `reset() void`

#### `close() void`

**Source:** [std/db/init.st:99](std/db/init.st#L99)

---

### Class: `Transaction`

**Properties:**

- `db: Database`
- `committed: bool`

**Methods:**

#### `constructor(database: Database) void`

#### `commit() void`

#### `rollback() void`

**Source:** [std/db/init.st:159](std/db/init.st#L159)

---

### Class: `Database`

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

#### `changes() int`

**Source:** [std/db/init.st:186](std/db/init.st#L186)

---
