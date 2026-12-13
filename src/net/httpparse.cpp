#include "httpparse.h"
#include <cstring>

bool httpParseRequest(char* buf, int len, HttpRequest& req) {
    buf[len] = '\0'; // Null-terminate the buffer to safely use C string functions

    char* headerEnd = strstr(buf, "\r\n\r\n");
    if (headerEnd == nullptr) return false;

    char* sp1 = strchr(buf, ' ');
    if(sp1 == nullptr || sp1 > headerEnd) return false;
    char* sp2 = strchr(sp1 + 1, ' ');
    if(sp2 == nullptr || sp2 > headerEnd) return false;
    
    *sp1 = '\0';
    *sp2 = '\0';
    req.method = buf;
    req.path = sp1 + 1;
    req.body = headerEnd +4; 
    req.bodyLen = len - (int)(req.body - buf);
    return true;
}

