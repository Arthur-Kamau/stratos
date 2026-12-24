---
title: template
---

# Package: template

## Functions

### `__template_create_context() int`

*Native function*

**Source:** [std/template/init.st:9](std/template/init.st#L9)

---

### `__template_set_string(ctxId: int, key: string, value: string) void`

*Native function*

**Source:** [std/template/init.st:10](std/template/init.st#L10)

---

### `__template_set_int(ctxId: int, key: string, value: int) void`

*Native function*

**Source:** [std/template/init.st:11](std/template/init.st#L11)

---

### `__template_set_double(ctxId: int, key: string, value: double) void`

*Native function*

**Source:** [std/template/init.st:12](std/template/init.st#L12)

---

### `__template_set_bool(ctxId: int, key: string, value: bool) void`

*Native function*

**Source:** [std/template/init.st:13](std/template/init.st#L13)

---

### `__template_set_array(ctxId: int, key: string, values: array<string>) void`

*Native function*

**Source:** [std/template/init.st:14](std/template/init.st#L14)

---

### `__template_render(templateString: string, ctxId: int) string`

*Native function*

**Source:** [std/template/init.st:15](std/template/init.st#L15)

---

### `__template_render_file(filePath: string, ctxId: int) string`

*Native function*

**Source:** [std/template/init.st:16](std/template/init.st#L16)

---

### `__template_free_context(ctxId: int) void`

*Native function*

**Source:** [std/template/init.st:17](std/template/init.st#L17)

---

### `__template_escape_html(str: string) string`

*Native function*

**Source:** [std/template/init.st:18](std/template/init.st#L18)

---

### `context() Context`

**Source:** [std/template/init.st:123](std/template/init.st#L123)

---

### `fromString(content: string) Template`

**Source:** [std/template/init.st:146](std/template/init.st#L146)

---

### `fromFile(path: string) Template`

**Source:** [std/template/init.st:154](std/template/init.st#L154)

---

### `render(templateString: string, ctx: Context) string`

**Source:** [std/template/init.st:163](std/template/init.st#L163)

---

### `renderFile(path: string, ctx: Context) string`

**Source:** [std/template/init.st:168](std/template/init.st#L168)

---

### `escapeHtml(str: string) string`

**Source:** [std/template/init.st:177](std/template/init.st#L177)

---

### `quick(templateString: string, pairs: array<string>) string`

**Source:** [std/template/init.st:190](std/template/init.st#L190)

---

### `htmlPage(title: string, body: string) string`

**Source:** [std/template/init.st:210](std/template/init.st#L210)

---

### `htmlPageWithHead(title: string, headContent: string, body: string) string`

**Source:** [std/template/init.st:215](std/template/init.st#L215)

---

### `htmlList(items: array<string>, ordered: bool) string`

**Source:** [std/template/init.st:224](std/template/init.st#L224)

---

### `htmlTable(headers: array<string>, rows: array<array<string>>) string`

**Source:** [std/template/init.st:235](std/template/init.st#L235)

---

### `htmlInput(inputType: string, name: string, placeholder: string) string`

**Source:** [std/template/init.st:253](std/template/init.st#L253)

---

### `htmlButton(text: string, btnType: string) string`

**Source:** [std/template/init.st:258](std/template/init.st#L258)

---

## Classes

### Class: `Context`

**Properties:**

- `ctxId: int`

**Methods:**

#### `constructor() void`

#### `set(key: string, value: string) Context`

#### `setInt(key: string, value: int) Context`

#### `setDouble(key: string, value: double) Context`

#### `setBool(key: string, value: bool) Context`

#### `setArray(key: string, values: array<string>) Context`

#### `free() void`

**Source:** [std/template/init.st:25](std/template/init.st#L25)

---

### Class: `Template`

**Properties:**

- `content: string`
- `isFile: bool`

**Methods:**

#### `constructor(templateContent: string, fromFile: bool) void`

#### `render(ctx: Context) string`

#### `renderWith(builder: fn(Context) void) string`

**Source:** [std/template/init.st:81](std/template/init.st#L81)

---
