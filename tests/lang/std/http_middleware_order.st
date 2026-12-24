package main;

use http;
use time;

// What a middleware does after next() runs after the handler, as in Express or Koa.
// The server listens on 127.0.0.1 on a port the system picks.
fn main() {
    var order: array<string> = [];
    val router = http.newRouter();
    router.use(fn(req: http.Request, res: http.Response, next: any) {
        order.push("outer before");
        next();
        order.push("outer after, status ${res.statusCode}");
        res.setHeader("X-Outer", "done");
    });
    router.use(fn(req: http.Request, res: http.Response, next: any) {
        order.push("inner before");
        if req.path == "/blocked" {
            res.sendStatus(403);
            return;
        }
        next();
        order.push("inner after");
    });
    router.get("/hi", fn(req: http.Request, res: http.Response) {
        order.push("handler");
        res.setStatus(201);
        res.send("hello " + req.queryParam("name"));
    });
    router.get("/blocked", fn(req: http.Request, res: http.Response) {
        order.push("handler that must not run");
        res.send("no");
    });

    val server = http.newServer(router);
    go fn() { server.listenAndServe("127.0.0.1", 0); };
    while !server.running { time.sleep(time.milliseconds(2)); }

    val client = http.newClient(5000);
    val base = "http://127.0.0.1:${server.port}";
    val response = client.get(base + "/hi?name=bob").await();
    println(response.statusCode);
    println(response.body);
    println(response.headers["X-Outer"]);
    for step in order { println(step); }

    order = [];
    val blocked = client.get(base + "/blocked").await();
    println(blocked.statusCode);
    for step in order { println(step); }

    println(client.get(base + "/nowhere").await().statusCode);
    val posted = client.post(base + "/hi", "payload").await();
    println(posted.statusCode);
    server.close();
}
