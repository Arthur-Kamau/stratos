package main;

use http;

fn main() {
    val url = http.parseURL("https://user@Example.com:8443/a/b?x=1&y=2#top").unwrap();
    println("${url.scheme} ${url.host} ${url.port} ${url.path} ${url.query} ${url.fragment}");
    val plain = http.parseURL("http://example.com").unwrap();
    println("${plain.host} ${plain.port} ${plain.path}");
    println(http.parseURL("not a url").isErr());
    println(http.parseURL("http://host:notaport/").isErr());

    val request = http.parseRequest("POST /items?kind=new&n=2 HTTP/1.1\r\nHost: example.com\r\nContent-Type: text/plain\r\n\r\nthe body").unwrap();
    println(request.method);
    println(request.path);
    println(request.queryParam("kind"));
    println(request.header("content-type"));
    println(request.header("Host"));
    println(request.body);
    println(http.parseRequest("nonsense").isErr());

    val response = http.Response();
    response.statusCode = 404;
    response.headers = {"Content-Type": "text/plain", "X-Test": "1"};
    response.body = "missing";
    println(http.buildResponse(response).replace("\r\n", "|"));
}
