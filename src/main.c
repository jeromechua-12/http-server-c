#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include "server.h"
#include <sys/socket.h>
#include <unistd.h>
#include <arpa/inet.h>
#include "handle_req.h"

typedef struct sockaddr SA;

int main(int argc, char *argv[]) {
    int connfd, listenfd, rc;
    struct sockaddr_storage clientaddr;
    socklen_t clientaddr_len;
    char s[INET6_ADDRSTRLEN];  /* client addr string */

    if (argc < 2) {
        fprintf(stderr, "Usage: %s <port>\n", argv[0]);
        exit(EXIT_FAILURE);
    }
    listenfd = open_listenfd(argv[1]);
    if (listenfd == -1)
        exit(EXIT_FAILURE);

    while (1) {
        clientaddr_len = sizeof(clientaddr);
        connfd =  accept(listenfd, (SA *)&clientaddr, &clientaddr_len);
        if (connfd == -1) {
            perror("accept");
            continue; 
        }

        inet_ntop(clientaddr.ss_family, get_in_addr((SA *)&clientaddr), s, sizeof(s));
        fprintf(stdout, "Accepted connection from %s\n", s);

        rc = handle_client(connfd);
        if (rc == -1) {
            exit(EXIT_FAILURE);
        } else {
            exit(EXIT_SUCCESS);
        }
    }
}
