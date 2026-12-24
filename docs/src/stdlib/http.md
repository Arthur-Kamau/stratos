---
title: http
---

# Package: http

## Dependencies

- time
- log
- io
- json
- concurrent

## Functions

### `newServer(router: Router) Server`

*Native function*

**Source:** [std/net/http/init.st:108](std/net/http/init.st#L108)

---

### `newRouter() Router`

*Native function*

**Source:** [std/net/http/init.st:109](std/net/http/init.st#L109)

---

### `newClient(timeout: int) Client`

*Native function*

::: warning Not implemented yet
`http.newClient` is declared but has no implementation. Calling it is a compile error.
:::

**Source:** [std/net/http/init.st:112](std/net/http/init.st#L112)

---

### `parseRequest(raw: string) Result<Request,Error>`

*Native function*

::: warning Not implemented yet
`http.parseRequest` is declared but has no implementation. Calling it is a compile error.
:::

**Source:** [std/net/http/init.st:115](std/net/http/init.st#L115)

---

### `buildResponse(response: Response) string`

*Native function*

::: warning Not implemented yet
`http.buildResponse` is declared but has no implementation. Calling it is a compile error.
:::

**Source:** [std/net/http/init.st:118](std/net/http/init.st#L118)

---

### `parseURL(urlStr: string) Result<URL,Error>`

*Native function*

::: warning Not implemented yet
`http.parseURL` is declared but has no implementation. Calling it is a compile error.
:::

**Source:** [std/net/http/init.st:121](std/net/http/init.st#L121)

---

### `serve(port: int, handler: Handler) void`

**Source:** [std/net/http/init.st:137](std/net/http/init.st#L137)

---

### `quickGet(urlStr: string) async.Promise<Response>`

**Source:** [std/net/http/init.st:146](std/net/http/init.st#L146)

---

### `quickPost(urlStr: string, bodyData: string) async.Promise<Response>`

**Source:** [std/net/http/init.st:152](std/net/http/init.st#L152)

---

### `postJSON(urlStr: string, data: json.JsonValue) async.Promise<Response>`

**Source:** [std/net/http/init.st:158](std/net/http/init.st#L158)

---

### `loggerMiddleware() Middleware`

**Source:** [std/net/http/init.st:165](std/net/http/init.st#L165)

---

### `corsMiddleware(allowOrigin: string) Middleware`

**Source:** [std/net/http/init.st:189](std/net/http/init.st#L189)

---

### `authMiddleware(validateToken: Function<string,bool>) Middleware`

**Source:** [std/net/http/init.st:204](std/net/http/init.st#L204)

---

### `rateLimitMiddleware(requestsPerMinute: int) Middleware`

**Source:** [std/net/http/init.st:229](std/net/http/init.st#L229)

---

### `jsonBodyMiddleware() Middleware`

**Source:** [std/net/http/init.st:245](std/net/http/init.st#L245)

---

### `staticMiddleware(directory: string) Middleware`

**Source:** [std/net/http/init.st:265](std/net/http/init.st#L265)

---

### `newRestAPI(basePath: string) RestAPI`

**Source:** [std/net/http/init.st:344](std/net/http/init.st#L344)

---

### `newSSE() SSE`

**Source:** [std/net/http/init.st:392](std/net/http/init.st#L392)

---

## Classes

### Class: `Request`

**Properties:**

- `method: HttpMethod`
- `url: string`
- `path: string`
- `query: Map<string,string>`
- `headers: Map<string,string>`
- `body: string`
- `params: Map<string,string>`
- `remoteAddr: string`

**Methods:**

#### `header(name: string) string`

#### `queryParam(name: string) string`

#### `param(name: string) string`

#### `json() Result<json.JsonValue,Error>`

**Source:** [std/net/http/init.st:26](std/net/http/init.st#L26)

---

### Class: `Response`

**Properties:**

- `statusCode: int`
- `headers: Map<string,string>`
- `body: string`
- `written: bool`

**Methods:**

#### `setHeader(name: string, value: string) void`

#### `setStatus(code: int) void`

#### `write(data: string) void`

#### `json(value: json.JsonValue) void`

#### `html(content: string) void`

#### `send(content: string) void`

#### `sendStatus(code: int) void`

#### `redirect(url: string) void`

**Source:** [std/net/http/init.st:42](std/net/http/init.st#L42)

---

### Class: `Router`

**Properties:**

- `routes: Array<Route>`
- `middleware: Array<Middleware>`

**Methods:**

#### `get(path: string, handler: Handler) void`

#### `post(path: string, handler: Handler) void`

#### `put(path: string, handler: Handler) void`

#### `delete(path: string, handler: Handler) void`

#### `patch(path: string, handler: Handler) void`

#### `use(middleware: Middleware) void`

#### `group(prefix: string) Router`

**Source:** [std/net/http/init.st:58](std/net/http/init.st#L58)

---

### Class: `Route`

**Properties:**

- `method: HttpMethod`
- `pattern: string`
- `handler: Handler`
- `middleware: Array<Middleware>`

**Source:** [std/net/http/init.st:71](std/net/http/init.st#L71)

---

### Class: `Server`

**Properties:**

- `addr: string`
- `port: int`
- `router: Router`
- `running: bool`

**Methods:**

#### `listen(port: int) void`

#### `listenAndServe(addr: string, port: int) void`

#### `close() void`

**Source:** [std/net/http/init.st:81](std/net/http/init.st#L81)

---

### Class: `Client`

**Properties:**

- `timeout: int`
- `headers: Map<string,string>`

**Methods:**

#### `get(url: string) async.Promise<Response>`

#### `post(url: string, body: string) async.Promise<Response>`

#### `put(url: string, body: string) async.Promise<Response>`

#### `delete(url: string) async.Promise<Response>`

#### `request(method: HttpMethod, url: string, body: string) async.Promise<Response>`

**Source:** [std/net/http/init.st:92](std/net/http/init.st#L92)

---

### Class: `URL`

**Properties:**

- `scheme: string`
- `host: string`
- `port: int`
- `path: string`
- `query: string`
- `fragment: string`

**Source:** [std/net/http/init.st:123](std/net/http/init.st#L123)

---

### Class: `RestAPI`

**Properties:**

- `router: Router`
- `basePath: string`

**Methods:**

#### `constructor(base: string) void`

#### `resource(name: string, handlers: ResourceHandlers) void`

**Source:** [std/net/http/init.st:297](std/net/http/init.st#L297)

---

### Class: `ResourceHandlers`

**Properties:**

- `list: Handler?`
- `create: Handler?`
- `show: Handler?`
- `update: Handler?`
- `remove: Handler?`

**Source:** [std/net/http/init.st:336](std/net/http/init.st#L336)

---

### Class: `WebSocket`

**Properties:**

- `conn: net.Conn`
- `onMessage: Function<string,void>`
- `onClose: Function`

**Methods:**

#### `send(message: string) void`

#### `close() void`

**Source:** [std/net/http/init.st:349](std/net/http/init.st#L349)

---

### Class: `SSE`

**Properties:**

- `clients: Array<Response>`
- `mutex: concurrent.Mutex`

**Methods:**

#### `constructor() void`

#### `handler() Handler`

#### `broadcast(event: string, data: string) void`

**Source:** [std/net/http/init.st:359](std/net/http/init.st#L359)

---

## Enums

### Enum: `HttpMethod`

**Variants:**

- `GET`
- `POST`
- `PUT`
- `DELETE`
- `PATCH`
- `HEAD`
- `OPTIONS`


---

## Variables

- `StatusOK: `

- `StatusCreated: `

- `StatusNoContent: `

- `StatusBadRequest: `

- `StatusUnauthorized: `

- `StatusForbidden: `

- `StatusNotFound: `

- `StatusMethodNotAllowed: `

- `StatusConflict: `

- `StatusInternalServerError: `

- `StatusNotImplemented: `

- `StatusServiceUnavailable: `
