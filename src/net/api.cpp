#include "api.h"
#include <cstdio>
#include <cstring>
#include <cstdlib>

static Controller* gCtrl = nullptr;
static NowMsFn gNowMs = nullptr;
static char out[4096];

void apiInit(Controller& ctrl, NowMsFn nowMs){
    gCtrl = &ctrl;
    gNowMs = nowMs;
}

// helper functions

// Finds "key" and returns a pointer to its value (after the colon), or nullptr.
static const char* findValue(const char* json, const char* key){
    char pattern[32]; 
    snprintf(pattern, sizeof(pattern), "\"%s\":\"", key);
    const char* p = strstr(json, pattern);
    if (p ==nullptr) return nullptr;
    p += strlen(pattern);
    while (*p == ' ' || *p == ';') p++;
    return p; 
}

// reads a string value
static bool jsonGetString(const char* json, const char* key, char* dst, size_t dstSize){
    const char* p = findValue(json, key);
    if (p == nullptr || *p != '"') return false;
    p++;
    int n = 0; 
    while (*p != '\0' && *p != '"'){
        if (*p == '\\' && p[1] != '\0') p++;     // keep the escaped character
        if (n < dstSize - 1) dst[n++] = *p;      // truncate if too long
        p++;
    }
    dst[n] = '\0';
    return *p == '"';
}

// Reads a whole-number value.
static bool jsonGetInt(const char* json, const char* key, long long& value) {
    const char* p = findValue(json, key);
    if (p == nullptr) return false;
    if (*p != '-' && (*p < '0' || *p > '9')) return false;
    value = strtoll(p, nullptr, 10);
    return true;
}

// Appends s to out at pos, escaping " and \ so the JSON stays valid.
static int appendEscaped(int pos, const char* s) {
    for (; *s != '\0' && pos < (int)sizeof(out) - 2; s++) {
        if (*s == '"' || *s == '\\') out[pos++] = '\\';
        out[pos++] = *s;
    }
    return pos;
}

// routes

// Handles the Get reminders route, returning a JSON array of reminders.
static void handleList(HttpResponse& res) {
    uint32_t nowSec = gNowMs() / 1000; 
    // the pos is a write cursor into the out buffer
    int pos = snprintf(out, sizeof(out), "{"); 

    for(int i = 0; i< gCtrl->queue.size(); i++){
        if (pos > (int)sizeof(out) - 300) break; //stops before buffer overflows
        const Reminder& r = gCtrl ->queue.at(i); 
        long inSec = (long)r.dueSec - (long)nowSec;
        // writes the characters into the buffer. 
        pos += snprintf(out + pos, sizeof(out) - pos, "%s{\"id\":%lu,\"text\":\"", 
                        i > 0 ? "," : "", (unsigned long)r.id);
        pos = appendEscaped(pos, r.text);
        pos += snprintf(out + pos, sizeof(out) - pos, "\",\"inSec\":%ld,\"repeatSec\":%lu}",
                        inSec, (unsigned long)r.repeatSec);
    }
    snprintf(out + pos, sizeof(out) - pos, "}");
    res.contentType = "application/json";
    res.body = out;
}

// hands the Post / reminders route. It reads a new reminder out of the JSOn that the phone sent
// puts it in the queue, and replies with the new reminders Id
static void handleAdd(const HttpRequest& req, HttpResponse& res) {
    res.contentType = "application/json";

    Reminder r{}; // clean struct so that no leftover memory bugs out 
    long long dueEpoch, nowEpoch, repeat = 0;
    if(!jsonGetString(req.body, "text", r.text, sizeof(r.text)) ||
        !jsonGetInt(req.body, "dueEpoch", dueEpoch) ||
        !jsonGetInt(req.body, "nowEpoch", nowEpoch)){
            res.status = "400 Bad Request";
            res.body = "{\"error\":\"need text, dueEpoch and nowEpoch\"}";
            return;
        }
    jsonGetInt(req.body, "repeatSec", repeat);
    long long delay = dueEpoch - nowEpoch;
    if (delay <0) delay = 0; 
    r.dueSec = gNowMs() / 1000 + (uint32_t)delay;
    r.repeatSec = repeat > 0 ?(uint32_t)repeat : 0;

    uint32_t id = gCtrl->queue.add(r);
    if (id ==0){
        res.status = "503 Service Unavailable";
        res.body = "{\"error\":\"queue full\"}";
        return;
    }
    snprintf(out, sizeof(out), "{\"id\":%lu}", (unsigned long)id);
    res.status = "201 Created";
    res.body = out;
}

// Answers the Delete / reminders route and removes the reminder indexed from the queue
static void handleDelete(const char* idText, HttpResponse& res) {
    res.contentType = "application/json";
    uint32_t id = strtoul(idText, nullptr, 10);
    if(id ==0 || !gCtrl ->queue.removeById(id)){
        res.status = "404 Not Found";
        res.body = "{\"error\":\"no such reminder\"}";
        return;
    }
    res.body = "{\"ok\":true}"; 
}

//handler
void apiHandle(const HttpRequest& req, HttpResponse& res) {
    bool isGet = strcmp(req.method, "GET") == 0;
    bool isPost = strcmp(req.method, "POST") == 0;
    bool isDelete = strcmp(req.method, "DELETE") == 0;

    if(isGet && strcmp(req.path, "/") == 0) {
        res.contentType = "text/html";
        res.body = "<h1>Wall Reminder</h1><p>page coming soon</p>";
    }
    else if(isGet && strcmp(req.path, "/reminders") == 0) {
        handleList(res);
    }
    else if(isPost && strcmp(req.path, "/reminders") == 0) {
        handleAdd(req, res);
    }
    else if(isDelete && strncmp(req.path, "/reminders/", 11) == 0) {
        handleDelete(req.path + 11, res);
    }
    else {
        res.status = "404 Not Found";
        res.body = "{\"error\":\"not found\"}";
    }
}
