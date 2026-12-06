#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>

#include "server.h"

#define MAX_CONN 20

void *get_in_addr(struct sockaddr *addr) {
    /* IPv4 or IPv6? */
    if (addr->sa_family == AF_INET) {
        struct sockaddr_in *s = (struct sockaddr_in *)addr;
        return &s->sin_addr;
    }
    struct sockaddr_in6 *s = (struct sockaddr_in6 *)addr;
    return &s->sin6_addr;
}

int open_listenfd(char *port) {
    int listenfd, rc, optval = 1;
    struct addrinfo hints, *result, *rp;

    memset(&hints, 0, sizeof(struct addrinfo));
    hints.ai_family = AF_UNSPEC; /* IPv4 or IPv6 */
    hints.ai_socktype = SOCK_STREAM; /* reliable connection */
    hints.ai_flags = AI_PASSIVE | AI_ADDRCONFIG;
    hints.ai_flags = AI_NUMERICSERV;  /* numeric port arg */

    if ((rc = getaddrinfo(NULL, port, &hints, &result)) != 0) {
        fprintf(stderr, "getaddrinfo: %s\n", gai_strerror(rc));
        return -1;
    }

    /* try list of address to bind */
    for (rp = result; rp; rp = result->ai_next) {
        listenfd = socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
        if (listenfd == -1)
            continue;

        /* allow reuse of address */
        if (setsockopt(listenfd, SOL_SOCKET, SO_REUSEADDR, (const void *)&optval, sizeof(int))) {
            perror("setsockopt");
            return -1;
        }

        if (bind(listenfd, rp->ai_addr, rp->ai_addrlen) == 0)
            break; /* success */
    }

    /* cleanup */
    freeaddrinfo(result);

    if (!rp)
        return -1;

    /* make socket listen for connections */
    if (listen(listenfd, MAX_CONN) == -1) {
        perror("listen");
        return -1;
    }
    fprintf(stdout, "Listening on port %s\n", port);
    return listenfd;
}
