#pragma once

struct HttpRequest {
    const char* method; // get, post, delete, options
    const char* path;
    const char* body;
    int bodyLen;
};

struct HttpResponse {
  const char* status = "200 OK";
  const char* contentType = "text/plain";
  const char* body = "";
};

using HttpHandler = void(*)(const HttpRequest& req, HttpResponse& res);

bool httpParseRequest(char* buf, int len, HttpRequest& req);