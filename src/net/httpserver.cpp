#include "httpserver.h"
#include <string.h>
#include <stdlib.h>

#include "pico/stdlib.h"
#include "pico/cyw43_arch.h"

#include "lwip/pbuf.h"
#include "lwip/tcp.h"

#define DEBUG_printf printf
#define BUF_SIZE 2048

static struct tcp_pcb *listening_pcb = NULL;
static struct tcp_pcb *client_pcb = NULL;

// taken from the tcpserver example in the repo: https://github.com/raspberrypi/pico-examples/blob/master/pico_w/wifi/tcp_server/picow_tcp_server.c

//closes a client connection and cleans up the pcb
static err_t closeClient(struct tcp_pcb *pcb){
    tcp_recv(pcb, NULL);
    tcp_err(pcb, NULL);
    client_pcb = NULL; 

    if (tcp_close(pcb) != ERR_OK) {
        tcp_abort(pcb);
        return ERR_ABRT;
    }
    return ERR_OK;
}

//lwIP calls this when there is an unexpected error
static void on_err(void *arg, err_t err){
    (void)arg;
    printf("HTTP: Connection error %d\n", err);
    client_pcb = NULL; 
}

//lwIp calls this when data is received from a client
static err_t on_recv(void *arg, struct tcp_pcb *tpcb, struct pbuf *p, err_t err){
    if (p == NULL) {
        // Connection closed by the client
        return closeClient(tpcb);
    }
    // Process the received data (p->payload) here
    tcp_recved(tpcb, p->tot_len);
    pbuf_free(p);

    //fixed http response
    static const char response[] = 
    "HTTP/1.1 200 OK\r\n"
        "Content-Type: text/plain\r\n"
        "Content-Length: 5\r\n"
        "Connection: close\r\n"
        "\r\n"
        "hello";

    err_t werr = tcp_write(tpcb, response, sizeof(response) - 1, TCP_WRITE_FLAG_COPY);
    if (werr != ERR_OK){
        printf("HTTP: tcp_write failed with error %d\n", werr);
    }
    tcp_output(tpcb);
    return closeClient(tpcb);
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
    tcp_recv(newpcb, on_recv);
    tcp_err(newpcb, on_err);
    printf("HTTP: Accepted new client connection\n");
    return ERR_OK;
}


bool httpServerStart(uint16_t port){
    //create a new connection pcb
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