#pragma once
#include <cstdint>
#include "httpparse.h"

struct Request{
    const char* method;
    const char* path;
    const char* body; 
    int bodyLength; 
};

struct Response{
    const char* status;
    const char* contentType;
    const char* body;
    int bodyLength;
};

using RequestHandler = void(*)(const Request&, Response&); 

bool httpServerStart(uint16_t port, HttpHandler h);