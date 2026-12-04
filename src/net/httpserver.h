#pragma once
#include <cstdint>

struct Request{
    const char* method;
    const char* path;
    const char* body; 
    const char* bodyLength; 
};

struct Response{
    const char* status;
    const char* contentType;
    const char* body;
    const char* bodyLength;
};

using RequestHandler = void(*)(const Request&, Response&); 

bool httpsServerStart(uint16_t port);