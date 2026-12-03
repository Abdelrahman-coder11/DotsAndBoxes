#define _POSIX_C_SOURCE 200809L
#include "net.h"

#include <arpa/inet.h>
#include <netdb.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

int net_listen_accept(int port) {
    int srv = socket(AF_INET, SOCK_STREAM, 0);
    if (srv < 0) { perror("socket"); return -1; }

    int yes = 1;
    setsockopt(srv, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof yes);

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof addr);
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons((unsigned short)port);

    if (bind(srv, (struct sockaddr *)&addr, sizeof addr) < 0) {
        perror("bind"); close(srv); return -1;
    }
    if (listen(srv, 1) < 0) { perror("listen"); close(srv); return -1; }

    printf("Waiting for opponent on port %d...\n", port);
    fflush(stdout);

    struct sockaddr_in peer;
    socklen_t len = sizeof peer;
    int fd = accept(srv, (struct sockaddr *)&peer, &len);
    if (fd < 0) { perror("accept"); close(srv); return -1; }

    char ip[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &peer.sin_addr, ip, sizeof ip);
    printf("Opponent connected from %s\n", ip);
    close(srv);                       /* only one opponent */
    return fd;
}

int net_connect(const char *host, const char *port) {
    struct addrinfo hints, *res, *r;
    memset(&hints, 0, sizeof hints);
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;

    int st = getaddrinfo(host, port, &hints, &res);
    if (st != 0) {
        fprintf(stderr, "getaddrinfo: %s\n", gai_strerror(st));
        return -1;
    }
    int fd = -1;
    for (r = res; r != NULL; r = r->ai_next) {
        fd = socket(r->ai_family, r->ai_socktype, r->ai_protocol);
        if (fd < 0) continue;
        if (connect(fd, r->ai_addr, r->ai_addrlen) == 0) break;
        close(fd);
        fd = -1;
    }
    freeaddrinfo(res);
    if (fd < 0) perror("connect");
    return fd;
}

int net_send_line(int fd, const char *line) {
    char out[256];
    int n = snprintf(out, sizeof out, "%s\n", line);
    int sent = 0;
    while (sent < n) {
        ssize_t w = send(fd, out + sent, (size_t)(n - sent), MSG_NOSIGNAL);
        if (w <= 0) return -1;
        sent += (int)w;
    }
    return 0;
}

int net_recv_line(int fd, char *buf, size_t n) {
    size_t i = 0;
    while (i + 1 < n) {
        char ch;
        ssize_t r = read(fd, &ch, 1);
        if (r <= 0) return -1;
        if (ch == '\n') break;
        if (ch != '\r') buf[i++] = ch;
    }
    buf[i] = '\0';
    return (int)i;
}
