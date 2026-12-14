#include <stdio.h>
#include <unistd.h>
#include "util.h"

ssize_t write_all(int fd, const void *buf, size_t n) {
    size_t nleft = n;
    ssize_t nwritten;
    const char *bufptr = buf;  /* track cur pos of buf */

    while (nleft > 0) {
        if ((nwritten = write(fd, bufptr, nleft)) < 0) {
                return -1;  /* errno set by write() */
        }
        nleft -= nwritten;
        bufptr += nwritten;
    }
    return n;
}
