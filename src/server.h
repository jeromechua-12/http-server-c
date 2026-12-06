#ifndef SERVER_H
#define SERVER_H

/* get IPv4 or IPv6 in_addr */
void *get_in_addr(struct sockaddr *addr);

/* returns listening socket */
int open_listenfd(char *port);

#endif
