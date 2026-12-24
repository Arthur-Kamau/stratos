---
title: xml
---

# Package: xml

## Functions

### `__xml_parse(xmlString: string) int`

*Native function*

**Source:** [std/encoding/xml/init.st:9](std/encoding/xml/init.st#L9)

---

### `__xml_stringify(nodeId: int) string`

*Native function*

**Source:** [std/encoding/xml/init.st:10](std/encoding/xml/init.st#L10)

---

### `__xml_get_tag(nodeId: int) string`

*Native function*

**Source:** [std/encoding/xml/init.st:11](std/encoding/xml/init.st#L11)

---

### `__xml_get_text(nodeId: int) string`

*Native function*

**Source:** [std/encoding/xml/init.st:12](std/encoding/xml/init.st#L12)

---

### `__xml_get_attr(nodeId: int, name: string) string`

*Native function*

**Source:** [std/encoding/xml/init.st:13](std/encoding/xml/init.st#L13)

---

### `__xml_has_attr(nodeId: int, name: string) bool`

*Native function*

**Source:** [std/encoding/xml/init.st:14](std/encoding/xml/init.st#L14)

---

### `__xml_get_attr_names(nodeId: int) array<string>`

*Native function*

**Source:** [std/encoding/xml/init.st:15](std/encoding/xml/init.st#L15)

---

### `__xml_child_count(nodeId: int) int`

*Native function*

**Source:** [std/encoding/xml/init.st:16](std/encoding/xml/init.st#L16)

---

### `__xml_get_child(nodeId: int, index: int) int`

*Native function*

**Source:** [std/encoding/xml/init.st:17](std/encoding/xml/init.st#L17)

---

### `__xml_find_by_tag(nodeId: int, tag: string) array<int>`

*Native function*

**Source:** [std/encoding/xml/init.st:18](std/encoding/xml/init.st#L18)

---

### `__xml_find_all_by_tag(nodeId: int, tag: string) array<int>`

*Native function*

**Source:** [std/encoding/xml/init.st:19](std/encoding/xml/init.st#L19)

---

### `__xml_free(nodeId: int) void`

*Native function*

**Source:** [std/encoding/xml/init.st:20](std/encoding/xml/init.st#L20)

---

### `__xml_create(tag: string) int`

*Native function*

**Source:** [std/encoding/xml/init.st:21](std/encoding/xml/init.st#L21)

---

### `__xml_set_text(nodeId: int, text: string) void`

*Native function*

**Source:** [std/encoding/xml/init.st:22](std/encoding/xml/init.st#L22)

---

### `__xml_set_attr(nodeId: int, name: string, value: string) void`

*Native function*

**Source:** [std/encoding/xml/init.st:23](std/encoding/xml/init.st#L23)

---

### `__xml_add_child(parentId: int, childId: int) void`

*Native function*

**Source:** [std/encoding/xml/init.st:24](std/encoding/xml/init.st#L24)

---

### `parse(xmlString: string) Node`

**Source:** [std/encoding/xml/init.st:168](std/encoding/xml/init.st#L168)

---

### `create(tag: string) Node`

**Source:** [std/encoding/xml/init.st:182](std/encoding/xml/init.st#L182)

---

### `stringify(node: Node) string`

**Source:** [std/encoding/xml/init.st:188](std/encoding/xml/init.st#L188)

---

### `builder(rootTag: string) Builder`

**Source:** [std/encoding/xml/init.st:262](std/encoding/xml/init.st#L262)

---

### `escapeText(text: string) string`

**Source:** [std/encoding/xml/init.st:271](std/encoding/xml/init.st#L271)

---

### `escapeAttr(value: string) string`

**Source:** [std/encoding/xml/init.st:280](std/encoding/xml/init.st#L280)

---

### `textElement(tag: string, content: string) Node`

**Source:** [std/encoding/xml/init.st:288](std/encoding/xml/init.st#L288)

---

## Classes

### Class: `Node`

**Properties:**

- `nodeId: int`

**Methods:**

#### `constructor(id: int) void`

#### `tag() string`

#### `text() string`

#### `setText(text: string) void`

#### `attr(name: string) string`

#### `hasAttr(name: string) bool`

#### `setAttr(name: string, value: string) void`

#### `attrNames() array<string>`

#### `childCount() int`

#### `child(index: int) Node`

#### `children() array<Node>`

#### `find(tag: string) array<Node>`

#### `findAll(tag: string) array<Node>`

#### `findFirst(tag: string) Node?`

#### `addChild(child: Node) void`

#### `toString() string`

#### `free() void`

**Source:** [std/encoding/xml/init.st:31](std/encoding/xml/init.st#L31)

---

### Class: `Builder`

**Properties:**

- `root: Node`
- `current: Node`

**Methods:**

#### `constructor(rootTag: string) void`

#### `attr(name: string, value: string) Builder`

#### `text(content: string) Builder`

#### `element(tag: string) Builder`

#### `textElement(tag: string, content: string) Builder`

#### `up() Builder`

#### `build() string`

#### `getRoot() Node`

**Source:** [std/encoding/xml/init.st:197](std/encoding/xml/init.st#L197)

---
