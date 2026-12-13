#include "httpserver.h"
#include <string.h>
#include <stdlib.h>

#include "pico/stdlib.h"
#include "pico/cyw43_arch.h"

#include "lwip/pbuf.h"
#include "lwip/tcp.h"

#include "httpparse.h"

#define BUF_SIZE 2048

static struct tcp_pcb *listening_pcb = NULL;
static struct tcp_pcb *client_pcb = NULL;
static char rxBuf[BUF_SIZE + 1];   // received request; +1 so there's always room for '\0'
static int  rxLen = 0;             // how many bytes are in rxBuf right now
static HttpHandler handler = nullptr;


// taken from the tcpserver example in the repo: https://github.com/raspberrypi/pico-examples/blob/master/pico_w/wifi/tcp_server/picow_tcp_server.c

// Body bytes still waiting to be handed to lwIP. A reply bigger than lwIP's
// send buffer (TCP_SND_BUF, ~11 KB) can't go in one tcp_write: we queue what
// fits, and lwIP calls on_sent each time the phone ACKs data, which frees
// room for the next piece. body always points at static memory (WEB_PAGE or
// api.cpp's out[]) so it stays valid until we're done.
static const char *txPtr = NULL;
static int txLeft = 0;

//closes a client connection and cleans up the pcb
static err_t closeClient(struct tcp_pcb *pcb){
    tcp_recv(pcb, NULL);
    tcp_err(pcb, NULL);
    tcp_sent(pcb, NULL);
    txLeft = 0;
    client_pcb = NULL;

    if (tcp_close(pcb) != ERR_OK) {
        tcp_abort(pcb);
        return ERR_ABRT;
    }
    return ERR_OK;
}

// Queues as much of the remaining body as lwIP will take right now.
static void sendMore(struct tcp_pcb *pcb){
    while (txLeft > 0) {
        int n = txLeft;
        int room = tcp_sndbuf(pcb);
        if (n > room) n = room;
        if (n <= 0) break;                          // buffer full: on_sent will call us again
        if (tcp_write(pcb, txPtr, n, TCP_WRITE_FLAG_COPY) != ERR_OK) break;
        txPtr  += n;
        txLeft -= n;
    }
    tcp_output(pcb);
}

// lwIP calls this when the client ACKed `len` bytes: room for more.
static err_t on_sent(void *arg, struct tcp_pcb *tpcb, u16_t len){
    (void)arg; (void)len;
    sendMore(tpcb);
    if (txLeft == 0) return closeClient(tpcb);      // all queued: tcp_close sends the rest, then FIN
    return ERR_OK;
}

// sends a complete http response: status line, headers, and body
// (the body may finish later, from on_sent)
static void sendResponse(struct tcp_pcb *pcb, const char *status, const char *contentType, const char *body){

    int bodyLen = strlen(body);
    char header[256];
    int headerLen = snprintf(header, sizeof(header),
        "HTTP/1.1 %s\r\n"
        "Access-Control-Allow-Origin: *\r\n"
        "Content-Type: %s\r\n"
        "Content-Length: %d\r\n"
        "Connection: close\r\n"
        "\r\n", status, contentType, bodyLen);
    // snprintf returns the length it WANTED to write; if that's more than the
    // buffer, tcp_write would read past the end of header[]. Clamp it.
    if (headerLen < 0) headerLen = 0;
    if (headerLen >= (int)sizeof(header)) headerLen = sizeof(header) - 1;

    err_t e = tcp_write(pcb, header, headerLen, TCP_WRITE_FLAG_COPY);
    if (e != ERR_OK) {
        printf("HTTP: tcp_write failed %d (header)\n", e);
        txLeft = 0;
        tcp_output(pcb);
        return;
    }
    txPtr = body;
    txLeft = bodyLen;
    sendMore(pcb);
}

// After sendResponse: close now if everything is queued, otherwise keep the
// connection open and let on_sent feed the rest.
static err_t finishOrWait(struct tcp_pcb *pcb){
    if (txLeft == 0) return closeClient(pcb);
    tcp_sent(pcb, on_sent);
    return ERR_OK;
}

// returns true once the whole request (header + body) is received in rxBuf
static bool requestComplete(){
    rxBuf[rxLen] = '\0'; //makes rxBuf a valid C string

    char *headerEnd = strstr(rxBuf, "\r\n\r\n");
    if (headerEnd == NULL){
        return false; //header hasnt fully arrived
    }
    
    int headerLen = (headerEnd - rxBuf) +4; 

    int contentLength = 0;
    char *cl = strstr(rxBuf, "Content-Length: ");
    if (cl != NULL && cl <headerEnd){
        contentLength = atoi(cl + strlen("Content-Length: "));
    }
    return rxLen >= headerLen + contentLength;
}

//lwIP calls this when there is an unexpected error
static void on_err(void *arg, err_t err){
    (void)arg;
    printf("HTTP: Connection error %d\n", err);
    txLeft = 0;
    client_pcb = NULL;
}

//lwIp calls this when data is received from a client
static err_t on_recv(void *arg, struct tcp_pcb *tpcb, struct pbuf *p, err_t err){
    (void)arg; 
    (void)err;
    if (p == NULL) {
        // Connection closed by the client
        return closeClient(tpcb);
    }
    // Still sending the previous reply? Ignore extra bytes (we answer one request per connection).
    if (txLeft > 0) {
        tcp_recved(tpcb, p->tot_len);
        pbuf_free(p);
        return ERR_OK;
    }
    // Process the received data (p->payload) here
   // Too big for our buffer? Refuse instead of overflowing.
    int space = BUF_SIZE - rxLen;
    if (p->tot_len > space) {
        tcp_recved(tpcb, p->tot_len);
        pbuf_free(p);
        sendResponse(tpcb, "413 Payload Too Large", "text/plain", "request too large");
        return closeClient(tpcb);
    }

    // Append this chunk to the buffer (walks the whole pbuf chain).
    rxLen += pbuf_copy_partial(p, rxBuf + rxLen, p->tot_len, 0);
    tcp_recved(tpcb, p->tot_len);
    pbuf_free(p);

    // Not all here yet, lwIP will call on_recv again with the next chunk.
    if (!requestComplete()) {
        return ERR_OK;
    }    
    HttpRequest req;
    if (!httpParseRequest(rxBuf, rxLen, req)) {
        sendResponse(tpcb, "400 Bad Request", "text/plain", "bad request");
        return closeClient(tpcb);
    }
    printf("HTTP: %s %s\n", req.method, req.path);

    // Browser CORS "preflight" before a JSON POST/DELETE: just say what's allowed.
    if (strcmp(req.method, "OPTIONS") == 0) {
        static const char preflight[] =
            "HTTP/1.1 204 No Content\r\n"
            "Access-Control-Allow-Origin: *\r\n"
            "Access-Control-Allow-Methods: GET, POST, DELETE, OPTIONS\r\n"
            "Access-Control-Allow-Headers: Content-Type\r\n"
            "Connection: close\r\n"
            "\r\n";
        tcp_write(tpcb, preflight, sizeof(preflight) - 1, TCP_WRITE_FLAG_COPY);
        tcp_output(tpcb);
        return closeClient(tpcb);
    }

    HttpResponse res;                               // defaults: 200, text/plain, ""
    if (handler != nullptr) {
        handler(req, res);                          // api.cpp decides the reply
    } else {
        res.status = "500 Internal Server Error";
        res.body = "no handler";
    }
    sendResponse(tpcb, res.status, res.contentType, res.body);
    return finishOrWait(tpcb);
}

// lwIP calls this when a new client connects to the port we are listening on. We can then set up the callbacks for this new connection.
static err_t on_accept(void *arg, struct tcp_pcb *newpcb, err_t err){
    (void)arg;
    if (err != ERR_OK || newpcb == NULL){
        printf("HTTP: Accept error %d\n", err);
        return ERR_VAL;
    }

    //already have a client
    if (client_pcb != NULL){
        printf("HTTP: Already have a client, rejecting new connection\n");
        tcp_abort(newpcb);
        return ERR_ABRT;
    }

    //take the connection here

    client_pcb = newpcb;
    rxLen = 0;
    tcp_recv(newpcb, on_recv);
    tcp_err(newpcb, on_err);
    printf("HTTP: Accepted new client connection\n");
    return ERR_OK;
}


bool httpServerStart(uint16_t port, HttpHandler h){
    //create a new connection pcb
    handler = h;
    struct tcp_pcb *pcb = tcp_new_ip_type(IPADDR_TYPE_ANY);
    if (pcb == NULL){
        printf("HTTP: Failed to create new PCB\n");
        return false;
    }

    // connect to the port
    err_t err = tcp_bind(pcb, IP_ANY_TYPE, port);
    if (err != ERR_OK){
        printf("HTTP: Failed to bind PCB to port %d, error %d\n", port, err);
        tcp_close(pcb);
        return false;
    }

    // start listening for incoming connections
    listening_pcb = tcp_listen_with_backlog(pcb, 1);
    if (listening_pcb == NULL){
        printf("HTTP: Failed to listen on port %d\n", port);
        tcp_close(pcb);
        return false;
    }

    // set the accept callback
    tcp_accept(listening_pcb, on_accept);
    printf("HTTP: Server started on port %d\n", port);
    return true;
}