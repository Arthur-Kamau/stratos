---
title: terminal
---

# Package: terminal

## Dependencies

- convert
- strings

## Functions

### `clear() void`

*Native function*

**Source:** [std/terminal/init.st:90](std/terminal/init.st#L90)

---

### `clearLine() void`

*Native function*

**Source:** [std/terminal/init.st:93](std/terminal/init.st#L93)

---

### `clearToBottom() void`

*Native function*

**Source:** [std/terminal/init.st:96](std/terminal/init.st#L96)

---

### `clearToTop() void`

*Native function*

**Source:** [std/terminal/init.st:99](std/terminal/init.st#L99)

---

### `moveCursor(row: int, col: int) void`

*Native function*

**Source:** [std/terminal/init.st:106](std/terminal/init.st#L106)

---

### `cursorUp(n: int) void`

*Native function*

**Source:** [std/terminal/init.st:109](std/terminal/init.st#L109)

---

### `cursorDown(n: int) void`

*Native function*

**Source:** [std/terminal/init.st:112](std/terminal/init.st#L112)

---

### `cursorLeft(n: int) void`

*Native function*

**Source:** [std/terminal/init.st:115](std/terminal/init.st#L115)

---

### `cursorRight(n: int) void`

*Native function*

**Source:** [std/terminal/init.st:118](std/terminal/init.st#L118)

---

### `saveCursor() void`

*Native function*

**Source:** [std/terminal/init.st:121](std/terminal/init.st#L121)

---

### `restoreCursor() void`

*Native function*

**Source:** [std/terminal/init.st:124](std/terminal/init.st#L124)

---

### `hideCursor() void`

*Native function*

**Source:** [std/terminal/init.st:127](std/terminal/init.st#L127)

---

### `showCursor() void`

*Native function*

**Source:** [std/terminal/init.st:130](std/terminal/init.st#L130)

---

### `getCursorPosition() Array<int>`

*Native function*

::: warning Not implemented yet
`terminal.getCursorPosition` is declared but has no implementation. Calling it is a compile error.
:::

**Source:** [std/terminal/init.st:133](std/terminal/init.st#L133)

---

### `setForeground(color: Color) void`

*Native function*

**Source:** [std/terminal/init.st:140](std/terminal/init.st#L140)

---

### `setBackground(color: Color) void`

*Native function*

**Source:** [std/terminal/init.st:143](std/terminal/init.st#L143)

---

### `setForegroundRGB(r: int, g: int, b: int) void`

*Native function*

**Source:** [std/terminal/init.st:146](std/terminal/init.st#L146)

---

### `setBackgroundRGB(r: int, g: int, b: int) void`

*Native function*

**Source:** [std/terminal/init.st:149](std/terminal/init.st#L149)

---

### `setStyle(style: Style) void`

*Native function*

**Source:** [std/terminal/init.st:152](std/terminal/init.st#L152)

---

### `reset() void`

*Native function*

**Source:** [std/terminal/init.st:155](std/terminal/init.st#L155)

---

### `getSize() TerminalSize`

*Native function*

**Source:** [std/terminal/init.st:162](std/terminal/init.st#L162)

---

### `getWidth() int`

*Native function*

**Source:** [std/terminal/init.st:165](std/terminal/init.st#L165)

---

### `getHeight() int`

*Native function*

**Source:** [std/terminal/init.st:168](std/terminal/init.st#L168)

---

### `supportsColor() bool`

*Native function*

**Source:** [std/terminal/init.st:171](std/terminal/init.st#L171)

---

### `isTTY() bool`

*Native function*

**Source:** [std/terminal/init.st:174](std/terminal/init.st#L174)

---

### `enableRawMode() void`

*Native function*

**Source:** [std/terminal/init.st:181](std/terminal/init.st#L181)

---

### `disableRawMode() void`

*Native function*

**Source:** [std/terminal/init.st:184](std/terminal/init.st#L184)

---

### `readChar() string`

*Native function*

**Source:** [std/terminal/init.st:187](std/terminal/init.st#L187)

---

### `readKey() Key`

*Native function*

**Source:** [std/terminal/init.st:190](std/terminal/init.st#L190)

---

### `readLine() string`

*Native function*

**Source:** [std/terminal/init.st:193](std/terminal/init.st#L193)

---

### `input(prompt: string) string`

*Native function*

**Source:** [std/terminal/init.st:196](std/terminal/init.st#L196)

---

### `hasInput() bool`

*Native function*

**Source:** [std/terminal/init.st:199](std/terminal/init.st#L199)

---

### `useAlternateScreen() void`

*Native function*

**Source:** [std/terminal/init.st:206](std/terminal/init.st#L206)

---

### `useMainScreen() void`

*Native function*

**Source:** [std/terminal/init.st:209](std/terminal/init.st#L209)

---

### `printColor(text: string, fg: Color) void`

**Source:** [std/terminal/init.st:216](std/terminal/init.st#L216)

---

### `printColorBg(text: string, fg: Color, bg: Color) void`

**Source:** [std/terminal/init.st:223](std/terminal/init.st#L223)

---

### `printStyled(text: string, style: Style) void`

**Source:** [std/terminal/init.st:231](std/terminal/init.st#L231)

---

### `printBold(text: string) void`

**Source:** [std/terminal/init.st:238](std/terminal/init.st#L238)

---

### `printItalic(text: string) void`

**Source:** [std/terminal/init.st:245](std/terminal/init.st#L245)

---

### `printUnderline(text: string) void`

**Source:** [std/terminal/init.st:252](std/terminal/init.st#L252)

---

### `printError(text: string) void`

**Source:** [std/terminal/init.st:259](std/terminal/init.st#L259)

---

### `printSuccess(text: string) void`

**Source:** [std/terminal/init.st:270](std/terminal/init.st#L270)

---

### `printWarning(text: string) void`

**Source:** [std/terminal/init.st:281](std/terminal/init.st#L281)

---

### `printInfo(text: string) void`

**Source:** [std/terminal/init.st:292](std/terminal/init.st#L292)

---

### `colored(text: string, fg: Color) string`

**Source:** [std/terminal/init.st:303](std/terminal/init.st#L303)

---

### `coloredBg(text: string, fg: Color, bg: Color) string`

**Source:** [std/terminal/init.st:309](std/terminal/init.st#L309)

---

### `getColorCode(color: Color, background: bool) string`

**Source:** [std/terminal/init.st:316](std/terminal/init.st#L316)

---

### `drawLine(width: int, char: string) void`

**Source:** [std/terminal/init.st:359](std/terminal/init.st#L359)

---

### `drawBox(x: int, y: int, width: int, height: int, title: string) void`

**Source:** [std/terminal/init.st:369](std/terminal/init.st#L369)

---

### `printCentered(text: string, row: int) void`

**Source:** [std/terminal/init.st:402](std/terminal/init.st#L402)

---

### `printAt(row: int, col: int, text: string) void`

**Source:** [std/terminal/init.st:410](std/terminal/init.st#L410)

---

### `drawProgressBar(current: int, total: int, width: int) void`

**Source:** [std/terminal/init.st:416](std/terminal/init.st#L416)

---

### `showMenu(title: string, items: Array<MenuItem>) int`

**Source:** [std/terminal/init.st:441](std/terminal/init.st#L441)

---

### `confirm(message: string) bool`

**Source:** [std/terminal/init.st:492](std/terminal/init.st#L492)

---

### `inputWithValidation(prompt: string, validator: Function<string,bool>) string`

**Source:** [std/terminal/init.st:501](std/terminal/init.st#L501)

---

### `newSpinner() Spinner`

**Source:** [std/terminal/init.st:531](std/terminal/init.st#L531)

---

### `printTable(headers: Array<string>, rows: Array<Array<string>>) void`

**Source:** [std/terminal/init.st:536](std/terminal/init.st#L536)

---

## Classes

### Class: `TerminalSize`

**Properties:**

- `width: int`
- `height: int`

**Source:** [std/terminal/init.st:45](std/terminal/init.st#L45)

---

### Class: `Key`

**Properties:**

- `char: string`
- `code: int`
- `ctrl: bool`
- `alt: bool`
- `shift: bool`

**Source:** [std/terminal/init.st:50](std/terminal/init.st#L50)

---

### Class: `MenuItem`

**Properties:**

- `label: string`
- `action: Function<void>`

**Source:** [std/terminal/init.st:436](std/terminal/init.st#L436)

---

### Class: `Spinner`

**Properties:**

- `frames: Array<string>`
- `currentFrame: int`
- `running: bool`

**Methods:**

#### `constructor() void`

#### `next() string`

**Source:** [std/terminal/init.st:513](std/terminal/init.st#L513)

---

## Enums

### Enum: `Color`

**Variants:**

- `BLACK`
- `RED`
- `GREEN`
- `YELLOW`
- `BLUE`
- `MAGENTA`
- `CYAN`
- `WHITE`
- `BRIGHT_BLACK`
- `BRIGHT_RED`
- `BRIGHT_GREEN`
- `BRIGHT_YELLOW`
- `BRIGHT_BLUE`
- `BRIGHT_MAGENTA`
- `BRIGHT_CYAN`
- `BRIGHT_WHITE`
- `DEFAULT`


---

### Enum: `Style`

**Variants:**

- `RESET`
- `BOLD`
- `DIM`
- `ITALIC`
- `UNDERLINE`
- `BLINK`
- `REVERSE`
- `HIDDEN`
- `STRIKETHROUGH`


---

## Variables

- `KEY_UP: `

- `KEY_DOWN: `

- `KEY_LEFT: `

- `KEY_RIGHT: `

- `KEY_ENTER: `

- `KEY_ESC: `

- `KEY_BACKSPACE: `

- `KEY_TAB: `

- `KEY_DELETE: `

- `KEY_HOME: `

- `KEY_END: `

- `KEY_PAGE_UP: `

- `KEY_PAGE_DOWN: `

- `KEY_F1: `

- `KEY_F2: `

- `KEY_F3: `

- `KEY_F4: `

- `KEY_F5: `

- `KEY_F6: `

- `KEY_F7: `

- `KEY_F8: `

- `KEY_F9: `

- `KEY_F10: `

- `KEY_F11: `

- `KEY_F12: `
