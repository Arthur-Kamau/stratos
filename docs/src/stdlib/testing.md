---
title: testing
---

# Package: testing

## Functions

### `assertEqual(actual: any, expected: any) void`

**Source:** [std/testing/init.st:18](std/testing/init.st#L18)

---

### `assertNotEqual(actual: any, expected: any) void`

**Source:** [std/testing/init.st:31](std/testing/init.st#L31)

---

### `assertTrue(value: bool) void`

**Source:** [std/testing/init.st:44](std/testing/init.st#L44)

---

### `assertFalse(value: bool) void`

**Source:** [std/testing/init.st:57](std/testing/init.st#L57)

---

### `expect(actual: any) any`

**Source:** [std/testing/init.st:74](std/testing/init.st#L74)

---

### `toBe(actual: any, expected: any) void`

**Source:** [std/testing/init.st:79](std/testing/init.st#L79)

---

### `toEqual(actual: any, expected: any) void`

**Source:** [std/testing/init.st:83](std/testing/init.st#L83)

---

### `toBeTrue(actual: any) void`

**Source:** [std/testing/init.st:87](std/testing/init.st#L87)

---

### `toBeFalse(actual: any) void`

**Source:** [std/testing/init.st:91](std/testing/init.st#L91)

---

### `toNotBe(actual: any, expected: any) void`

**Source:** [std/testing/init.st:95](std/testing/init.st#L95)

---

### `describe(suiteName: string, suiteBody: Function) void`

**Source:** [std/testing/init.st:104](std/testing/init.st#L104)

---

### `it(testName: string, testBody: Function) void`

**Source:** [std/testing/init.st:112](std/testing/init.st#L112)

---

### `skip(testName: string, testBody: Function) void`

**Source:** [std/testing/init.st:118](std/testing/init.st#L118)

---

### `beforeEach(action: Function) void`

**Source:** [std/testing/init.st:124](std/testing/init.st#L124)

---

### `afterEach(action: Function) void`

**Source:** [std/testing/init.st:128](std/testing/init.st#L128)

---

### `beforeAll(action: Function) void`

**Source:** [std/testing/init.st:132](std/testing/init.st#L132)

---

### `afterAll(action: Function) void`

**Source:** [std/testing/init.st:136](std/testing/init.st#L136)

---

### `printSummary() void`

**Source:** [std/testing/init.st:145](std/testing/init.st#L145)

---

### `resetTests() void`

**Source:** [std/testing/init.st:158](std/testing/init.st#L158)

---

### `getPassedCount() int`

**Source:** [std/testing/init.st:165](std/testing/init.st#L165)

---

### `getFailedCount() int`

**Source:** [std/testing/init.st:170](std/testing/init.st#L170)

---

### `getSkippedCount() int`

**Source:** [std/testing/init.st:175](std/testing/init.st#L175)

---

## Variables

- `testsPassed: `

- `testsFailed: `

- `testsSkipped: `

- `currentSuiteName: `

- `currentTestName: `
