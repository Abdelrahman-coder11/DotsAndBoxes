#ifndef NET_H
#define NET_H

#include <stddef.h>

/* Host: listen on `port`, wait for ONE opponent. Returns connected fd or -1. */
int net_listen_accept(int port);

/* Client: connect to host:port. Returns connected fd or -1. */
int net_connect(const char *host, const char *port);

/* Sends `line` followed by '\n'. Returns 0 on success, -1 on error. */
int net_send_line(int fd, const char *line);

/* Reads one line (without '\n') into buf. Returns its length, -1 on EOF/error. */
int net_recv_line(int fd, char *buf, size_t n);

#endif /* NET_H */
