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

**Source:** [std/crypto/init.st:58](std/crypto/init.st#L58)

---

### `sha1(data: any) any`

*Native function*

**Source:** [std/crypto/init.st:59](std/crypto/init.st#L59)

---

### `sha256(data: any) any`

*Native function*

**Source:** [std/crypto/init.st:60](std/crypto/init.st#L60)

---

### `sha512(data: any) any`

*Native function*

**Source:** [std/crypto/init.st:61](std/crypto/init.st#L61)

---

### `md5String(s: string) string`

*Native function*

**Source:** [std/crypto/init.st:64](std/crypto/init.st#L64)

---

### `sha1String(s: string) string`

*Native function*

**Source:** [std/crypto/init.st:65](std/crypto/init.st#L65)

---

### `sha256String(s: string) string`

*Native function*

**Source:** [std/crypto/init.st:66](std/crypto/init.st#L66)

---

### `sha512String(s: string) string`

*Native function*

**Source:** [std/crypto/init.st:67](std/crypto/init.st#L67)

---

### `newHash(algorithm: string) Hash`

*Native function*

**Source:** [std/crypto/init.st:70](std/crypto/init.st#L70)

---

### `newHMAC(algorithm: string, key: Array<byte>) HMAC`

*Native function*

**Source:** [std/crypto/init.st:71](std/crypto/init.st#L71)

---

### `aesEncrypt(plaintext: Array<byte>, key: Array<byte>, iv: Array<byte>) Array<byte>`

*Native function*

**Source:** [std/crypto/init.st:74](std/crypto/init.st#L74)

---

### `aesDecrypt(ciphertext: Array<byte>, key: Array<byte>, iv: Array<byte>) Array<byte>`

*Native function*

**Source:** [std/crypto/init.st:75](std/crypto/init.st#L75)

---

### `newCipher(algorithm: string, key: Array<byte>, iv: Array<byte>) Cipher`

*Native function*

**Source:** [std/crypto/init.st:78](std/crypto/init.st#L78)

---

### `randomBytes(length: int) Array<byte>`

*Native function*

**Source:** [std/crypto/init.st:81](std/crypto/init.st#L81)

---

### `randomHex(length: int) string`

*Native function*

**Source:** [std/crypto/init.st:82](std/crypto/init.st#L82)

---

### `randomBase64(length: int) string`

*Native function*

**Source:** [std/crypto/init.st:83](std/crypto/init.st#L83)

---

### `pbkdf2(password: string, salt: Array<byte>, iterations: int, keyLength: int, algorithm: string) Array<byte>`

*Native function*

**Source:** [std/crypto/init.st:86](std/crypto/init.st#L86)

---

### `bcrypt(password: string, rounds: int) string`

*Native function*

**Source:** [std/crypto/init.st:87](std/crypto/init.st#L87)

---

### `bcryptVerify(password: string, hash: string) bool`

*Native function*

**Source:** [std/crypto/init.st:88](std/crypto/init.st#L88)

---

### `generateRSAKeyPair(bits: int) KeyPair`

*Native function*

**Source:** [std/crypto/init.st:91](std/crypto/init.st#L91)

---

### `rsaEncrypt(plaintext: Array<byte>, publicKey: Array<byte>) Array<byte>`

*Native function*

**Source:** [std/crypto/init.st:92](std/crypto/init.st#L92)

---

### `rsaDecrypt(ciphertext: Array<byte>, privateKey: Array<byte>) Array<byte>`

*Native function*

**Source:** [std/crypto/init.st:93](std/crypto/init.st#L93)

---

### `rsaSign(data: Array<byte>, privateKey: Array<byte>) Array<byte>`

*Native function*

**Source:** [std/crypto/init.st:94](std/crypto/init.st#L94)

---

### `rsaVerify(data: Array<byte>, signature: Array<byte>, publicKey: Array<byte>) bool`

*Native function*

**Source:** [std/crypto/init.st:95](std/crypto/init.st#L95)

---

### `quickMD5(s: string) string`

**Source:** [std/crypto/init.st:102](std/crypto/init.st#L102)

---

### `quickSHA256(s: string) string`

**Source:** [std/crypto/init.st:106](std/crypto/init.st#L106)

---

### `hashFile(path: string, algorithm: string) Result<string,Error>`

**Source:** [std/crypto/init.st:113](std/crypto/init.st#L113)

---

### `verifyChecksum(path: string, expectedHash: string, algorithm: string) Result<bool,Error>`

**Source:** [std/crypto/init.st:139](std/crypto/init.st#L139)

---

### `hashPassword(password: string) string`

**Source:** [std/crypto/init.st:151](std/crypto/init.st#L151)

---

### `verifyPassword(password: string, hash: string) bool`

**Source:** [std/crypto/init.st:155](std/crypto/init.st#L155)

---

### `generateToken(length: int) string`

**Source:** [std/crypto/init.st:160](std/crypto/init.st#L160)

---

### `byteToHex(b: int) string`

**Source:** [std/crypto/init.st:165](std/crypto/init.st#L165)

---

### `uuid() string`

**Source:** [std/crypto/init.st:173](std/crypto/init.st#L173)

---

### `secureCompare(a: string, b: string) bool`

**Source:** [std/crypto/init.st:195](std/crypto/init.st#L195)

---

### `newAuthToken(secret: string) AuthToken`

**Source:** [std/crypto/init.st:234](std/crypto/init.st#L234)

---

### `newJWT(secret: string) JWTToken`

**Source:** [std/crypto/init.st:310](std/crypto/init.st#L310)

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

**Source:** [std/crypto/init.st:47](std/crypto/init.st#L47)

---

### Class: `AuthToken`

**Properties:**

- `secret: string`
- `algorithm: string`

**Methods:**

#### `constructor(secretKey: string) void`

#### `sign(message: string) string`

#### `verify(message: string, signature: string) bool`

**Source:** [std/crypto/init.st:213](std/crypto/init.st#L213)

---

### Class: `JWTToken`

**Properties:**

- `secret: string`

**Methods:**

#### `constructor(secretKey: string) void`

**Source:** [std/crypto/init.st:239](std/crypto/init.st#L239)

---
