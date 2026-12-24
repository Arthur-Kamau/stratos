// Test: Method calls within the same module (similar to http module structure)

package main;

use log;

// A class whose methods are called from a function in the same module
class Router {
    pub var routes: int;

    constructor() {
        this.routes = 0;
    }

    pub fn get(path: string) void {
        this.routes = this.routes + 1;
    }

    pub fn post(path: string) void {
        this.routes = this.routes + 1;
    }
}

// Factory function
fn newRouter() Router {
    return Router();
}

// Function that uses the router - similar to http serve()
fn serve(port: int) {
    val router = newRouter();
    router.get("*");
    router.post("/items");
    log.info("Server started on port " + port + " with " + router.routes + " routes");
}

fn main() {
    log.info("=== Method Test 2 ===");
    serve(8080);
    log.info("=== Test Complete ===");
}
