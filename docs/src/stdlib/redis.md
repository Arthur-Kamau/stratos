---
title: redis
---

# Package: redis

## Functions

### `__redis_connect(host: string, port: int) any`

*Native function*

**Source:** [std/db/redis/init.st:10](std/db/redis/init.st#L10)

---

### `__redis_connect_auth(host: string, port: int, password: string) any`

*Native function*

**Source:** [std/db/redis/init.st:11](std/db/redis/init.st#L11)

---

### `__redis_close(handle: any) void`

*Native function*

**Source:** [std/db/redis/init.st:12](std/db/redis/init.st#L12)

---

### `__redis_ping(handle: any) bool`

*Native function*

**Source:** [std/db/redis/init.st:13](std/db/redis/init.st#L13)

---

### `__redis_select(handle: any, db: int) bool`

*Native function*

**Source:** [std/db/redis/init.st:14](std/db/redis/init.st#L14)

---

### `__redis_flushdb(handle: any) bool`

*Native function*

**Source:** [std/db/redis/init.st:15](std/db/redis/init.st#L15)

---

### `__redis_get(handle: any, key: string) string`

*Native function*

**Source:** [std/db/redis/init.st:18](std/db/redis/init.st#L18)

---

### `__redis_set(handle: any, key: string, value: string) bool`

*Native function*

**Source:** [std/db/redis/init.st:19](std/db/redis/init.st#L19)

---

### `__redis_setex(handle: any, key: string, value: string, seconds: int) bool`

*Native function*

**Source:** [std/db/redis/init.st:20](std/db/redis/init.st#L20)

---

### `__redis_del(handle: any, key: string) int`

*Native function*

**Source:** [std/db/redis/init.st:21](std/db/redis/init.st#L21)

---

### `__redis_exists(handle: any, key: string) bool`

*Native function*

**Source:** [std/db/redis/init.st:22](std/db/redis/init.st#L22)

---

### `__redis_expire(handle: any, key: string, seconds: int) bool`

*Native function*

**Source:** [std/db/redis/init.st:23](std/db/redis/init.st#L23)

---

### `__redis_ttl(handle: any, key: string) int`

*Native function*

**Source:** [std/db/redis/init.st:24](std/db/redis/init.st#L24)

---

### `__redis_incr(handle: any, key: string) int`

*Native function*

**Source:** [std/db/redis/init.st:25](std/db/redis/init.st#L25)

---

### `__redis_decr(handle: any, key: string) int`

*Native function*

**Source:** [std/db/redis/init.st:26](std/db/redis/init.st#L26)

---

### `__redis_keys(handle: any, pattern: string) array<string>`

*Native function*

**Source:** [std/db/redis/init.st:27](std/db/redis/init.st#L27)

---

### `__redis_hget(handle: any, key: string, field: string) string`

*Native function*

**Source:** [std/db/redis/init.st:30](std/db/redis/init.st#L30)

---

### `__redis_hset(handle: any, key: string, field: string, value: string) bool`

*Native function*

**Source:** [std/db/redis/init.st:31](std/db/redis/init.st#L31)

---

### `__redis_hdel(handle: any, key: string, field: string) int`

*Native function*

**Source:** [std/db/redis/init.st:32](std/db/redis/init.st#L32)

---

### `__redis_hexists(handle: any, key: string, field: string) bool`

*Native function*

**Source:** [std/db/redis/init.st:33](std/db/redis/init.st#L33)

---

### `__redis_hgetall(handle: any, key: string) array<string>`

*Native function*

**Source:** [std/db/redis/init.st:34](std/db/redis/init.st#L34)

---

### `__redis_hkeys(handle: any, key: string) array<string>`

*Native function*

**Source:** [std/db/redis/init.st:35](std/db/redis/init.st#L35)

---

### `__redis_lpush(handle: any, key: string, value: string) int`

*Native function*

**Source:** [std/db/redis/init.st:38](std/db/redis/init.st#L38)

---

### `__redis_rpush(handle: any, key: string, value: string) int`

*Native function*

**Source:** [std/db/redis/init.st:39](std/db/redis/init.st#L39)

---

### `__redis_lpop(handle: any, key: string) string`

*Native function*

**Source:** [std/db/redis/init.st:40](std/db/redis/init.st#L40)

---

### `__redis_rpop(handle: any, key: string) string`

*Native function*

**Source:** [std/db/redis/init.st:41](std/db/redis/init.st#L41)

---

### `__redis_lrange(handle: any, key: string, start: int, stop: int) array<string>`

*Native function*

**Source:** [std/db/redis/init.st:42](std/db/redis/init.st#L42)

---

### `__redis_llen(handle: any, key: string) int`

*Native function*

**Source:** [std/db/redis/init.st:43](std/db/redis/init.st#L43)

---

### `__redis_sadd(handle: any, key: string, member: string) int`

*Native function*

**Source:** [std/db/redis/init.st:46](std/db/redis/init.st#L46)

---

### `__redis_srem(handle: any, key: string, member: string) int`

*Native function*

**Source:** [std/db/redis/init.st:47](std/db/redis/init.st#L47)

---

### `__redis_sismember(handle: any, key: string, member: string) bool`

*Native function*

**Source:** [std/db/redis/init.st:48](std/db/redis/init.st#L48)

---

### `__redis_smembers(handle: any, key: string) array<string>`

*Native function*

**Source:** [std/db/redis/init.st:49](std/db/redis/init.st#L49)

---

### `__redis_publish(handle: any, channel: string, message: string) int`

*Native function*

**Source:** [std/db/redis/init.st:52](std/db/redis/init.st#L52)

---

### `connect(host: string, port: int) Client`

**Source:** [std/db/redis/init.st:289](std/db/redis/init.st#L289)

---

### `connectAuth(host: string, port: int, password: string) Client`

**Source:** [std/db/redis/init.st:298](std/db/redis/init.st#L298)

---

### `connectLocal() Client`

**Source:** [std/db/redis/init.st:304](std/db/redis/init.st#L304)

---

### `parseHashPairs(pairs: array<string>) array<array<string>>`

**Source:** [std/db/redis/init.st:314](std/db/redis/init.st#L314)

---

## Classes

### Class: `Client`

**Properties:**

- `handle: any`

**Methods:**

#### `constructor(connHandle: any) void`

#### `close() void`

#### `ping() bool`

#### `select(db: int) bool`

#### `flushDb() bool`

#### `get(key: string) string`

#### `set(key: string, value: string) bool`

#### `setEx(key: string, value: string, seconds: int) bool`

#### `del(key: string) int`

#### `exists(key: string) bool`

#### `expire(key: string, seconds: int) bool`

#### `ttl(key: string) int`

#### `incr(key: string) int`

#### `decr(key: string) int`

#### `keys(pattern: string) array<string>`

#### `hget(key: string, field: string) string`

#### `hset(key: string, field: string, value: string) bool`

#### `hdel(key: string, field: string) int`

#### `hexists(key: string, field: string) bool`

#### `hgetall(key: string) array<string>`

#### `hkeys(key: string) array<string>`

#### `lpush(key: string, value: string) int`

#### `rpush(key: string, value: string) int`

#### `lpop(key: string) string`

#### `rpop(key: string) string`

#### `lrange(key: string, start: int, stop: int) array<string>`

#### `llen(key: string) int`

#### `sadd(key: string, member: string) int`

#### `srem(key: string, member: string) int`

#### `sismember(key: string, member: string) bool`

#### `smembers(key: string) array<string>`

#### `publish(channel: string, message: string) int`

**Source:** [std/db/redis/init.st:59](std/db/redis/init.st#L59)

---
