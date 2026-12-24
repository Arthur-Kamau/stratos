---
title: crypto
---

# Package: crypto

## Dependencies

- io
- strings
- base64
- json

## Functions

### `md5(data: any) any`

*Native function*

**Source:** [std/crypto/init.st:57](std/crypto/init.st#L57)

---

### `sha1(data: any) any`

*Native function*

**Source:** [std/crypto/init.st:58](std/crypto/init.st#L58)

---

### `sha256(data: any) any`

*Native function*

**Source:** [std/crypto/init.st:59](std/crypto/init.st#L59)

---

### `sha512(data: any) any`

*Native function*

**Source:** [std/crypto/init.st:60](std/crypto/init.st#L60)

---

### `md5String(s: string) string`

*Native function*

**Source:** [std/crypto/init.st:63](std/crypto/init.st#L63)

---

### `sha1String(s: string) string`

*Native function*

**Source:** [std/crypto/init.st:64](std/crypto/init.st#L64)

---

### `sha256String(s: string) string`

*Native function*

**Source:** [std/crypto/init.st:65](std/crypto/init.st#L65)

---

### `sha512String(s: string) string`

*Native function*

**Source:** [std/crypto/init.st:66](std/crypto/init.st#L66)

---

### `newHash(algorithm: string) Hash`

*Native function*

**Source:** [std/crypto/init.st:69](std/crypto/init.st#L69)

---

### `newHMAC(algorithm: string, key: Array<byte>) HMAC`

*Native function*

**Source:** [std/crypto/init.st:70](std/crypto/init.st#L70)

---

### `aesEncrypt(plaintext: Array<byte>, key: Array<byte>, iv: Array<byte>) Array<byte>`

*Native function*

**Source:** [std/crypto/init.st:73](std/crypto/init.st#L73)

---

### `aesDecrypt(ciphertext: Array<byte>, key: Array<byte>, iv: Array<byte>) Array<byte>`

*Native function*

**Source:** [std/crypto/init.st:74](std/crypto/init.st#L74)

---

### `newCipher(algorithm: string, key: Array<byte>, iv: Array<byte>) Cipher`

*Native function*

::: warning Not implemented yet
`crypto.newCipher` is declared but has no implementation. Calling it is a compile error.
:::

**Source:** [std/crypto/init.st:77](std/crypto/init.st#L77)

---

### `randomBytes(length: int) Array<byte>`

*Native function*

**Source:** [std/crypto/init.st:80](std/crypto/init.st#L80)

---

### `randomHex(length: int) string`

*Native function*

**Source:** [std/crypto/init.st:81](std/crypto/init.st#L81)

---

### `randomBase64(length: int) string`

*Native function*

**Source:** [std/crypto/init.st:82](std/crypto/init.st#L82)

---

### `pbkdf2(password: string, salt: Array<byte>, iterations: int, keyLength: int, algorithm: string) Array<byte>`

*Native function*

**Source:** [std/crypto/init.st:85](std/crypto/init.st#L85)

---

### `bcrypt(password: string, rounds: int) string`

*Native function*

**Source:** [std/crypto/init.st:86](std/crypto/init.st#L86)

---

### `bcryptVerify(password: string, hash: string) bool`

*Native function*

**Source:** [std/crypto/init.st:87](std/crypto/init.st#L87)

---

### `generateRSAKeyPair(bits: int) KeyPair`

*Native function*

::: warning Not implemented yet
`crypto.generateRSAKeyPair` is declared but has no implementation. Calling it is a compile error.
:::

**Source:** [std/crypto/init.st:90](std/crypto/init.st#L90)

---

### `rsaEncrypt(plaintext: Array<byte>, publicKey: Array<byte>) Array<byte>`

*Native function*

::: warning Not implemented yet
`crypto.rsaEncrypt` is declared but has no implementation. Calling it is a compile error.
:::

**Source:** [std/crypto/init.st:91](std/crypto/init.st#L91)

---

### `rsaDecrypt(ciphertext: Array<byte>, privateKey: Array<byte>) Array<byte>`

*Native function*

::: warning Not implemented yet
`crypto.rsaDecrypt` is declared but has no implementation. Calling it is a compile error.
:::

**Source:** [std/crypto/init.st:92](std/crypto/init.st#L92)

---

### `rsaSign(data: Array<byte>, privateKey: Array<byte>) Array<byte>`

*Native function*

::: warning Not implemented yet
`crypto.rsaSign` is declared but has no implementation. Calling it is a compile error.
:::

**Source:** [std/crypto/init.st:93](std/crypto/init.st#L93)

---

### `rsaVerify(data: Array<byte>, signature: Array<byte>, publicKey: Array<byte>) bool`

*Native function*

::: warning Not implemented yet
`crypto.rsaVerify` is declared but has no implementation. Calling it is a compile error.
:::

**Source:** [std/crypto/init.st:94](std/crypto/init.st#L94)

---

### `quickMD5(s: string) string`

**Source:** [std/crypto/init.st:101](std/crypto/init.st#L101)

---

### `quickSHA256(s: string) string`

**Source:** [std/crypto/init.st:105](std/crypto/init.st#L105)

---

### `hashFile(path: string, algorithm: string) Result<string,Error>`

**Source:** [std/crypto/init.st:112](std/crypto/init.st#L112)

---

### `verifyChecksum(path: string, expectedHash: string, algorithm: string) Result<bool,Error>`

**Source:** [std/crypto/init.st:138](std/crypto/init.st#L138)

---

### `hashPassword(password: string) string`

**Source:** [std/crypto/init.st:150](std/crypto/init.st#L150)

---

### `verifyPassword(password: string, hash: string) bool`

**Source:** [std/crypto/init.st:154](std/crypto/init.st#L154)

---

### `generateToken(length: int) string`

**Source:** [std/crypto/init.st:159](std/crypto/init.st#L159)

---

### `byteToHex(b: int) string`

**Source:** [std/crypto/init.st:164](std/crypto/init.st#L164)

---

### `uuid() string`

**Source:** [std/crypto/init.st:172](std/crypto/init.st#L172)

---

### `secureCompare(a: string, b: string) bool`

**Source:** [std/crypto/init.st:194](std/crypto/init.st#L194)

---

### `newAuthToken(secret: string) AuthToken`

**Source:** [std/crypto/init.st:233](std/crypto/init.st#L233)

---

### `newJWT(secret: string) JWTToken`

**Source:** [std/crypto/init.st:309](std/crypto/init.st#L309)

---

## Classes

### Class: `Hash`

**Properties:**

- `algorithm: string`
- `data: Array<byte>`

**Methods:**

#### `update(data: Array<byte>) Hash`

#### `updateString(s: string) Hash`

#### `digest() Array<byte>`

#### `digestHex() string`

#### `digestBase64() string`

**Source:** [std/crypto/init.st:15](std/crypto/init.st#L15)

---

### Class: `Cipher`

**Properties:**

- `algorithm: string`
- `key: Array<byte>`
- `iv: Array<byte>`

**Methods:**

#### `encrypt(plaintext: Array<byte>) Array<byte>`

#### `decrypt(ciphertext: Array<byte>) Array<byte>`

#### `encryptString(plaintext: string) string`

#### `decryptString(ciphertext: string) string`

**Source:** [std/crypto/init.st:26](std/crypto/init.st#L26)

---

### Class: `HMAC`

**Properties:**

- `algorithm: string`
- `key: Array<byte>`

**Methods:**

#### `update(data: Array<byte>) HMAC`

#### `digest() Array<byte>`

#### `digestHex() string`

**Source:** [std/crypto/init.st:37](std/crypto/init.st#L37)

---

### Class: `KeyPair`

**Properties:**

- `publicKey: Array<byte>`
- `privateKey: Array<byte>`

**Source:** [std/crypto/init.st:46](std/crypto/init.st#L46)

---

### Class: `AuthToken`

**Properties:**

- `secret: string`
- `algorithm: string`

**Methods:**

#### `constructor(secretKey: string) void`

#### `sign(message: string) string`

#### `verify(message: string, signature: string) bool`

**Source:** [std/crypto/init.st:212](std/crypto/init.st#L212)

---

### Class: `JWTToken`

**Properties:**

- `secret: string`

**Methods:**

#### `constructor(secretKey: string) void`

**Source:** [std/crypto/init.st:238](std/crypto/init.st#L238)

---
