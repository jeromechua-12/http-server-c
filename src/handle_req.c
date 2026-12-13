#include <stdio.h>
#include <stdlib.h>
#include "handle_req.h"
#include <string.h>
#include <strings.h>
#include <sys/socket.h>
#include <unistd.h>

#define BUF_SIZE 4096
#define CRLF "\r\n"

/* simple HTTP request struct */
typedef struct http_req {
    char *method;
    char *uri;
    char *version;
} http_req;

/* parse start line to get method, uri and version */
int parse_start_line(char *start_line, http_req *req) {
    char *saveptr;

    char *method = strtok_r(start_line, " ", &saveptr);
    char *path = strtok_r(NULL, " ", &saveptr);
    char *version = strtok_r(NULL, " ", &saveptr);

    if (method == NULL || path == NULL || version == NULL) {
        return -1;
    }

    /* method */
    req->method = malloc(strlen(method) + 1);
    if (req->method == NULL) {
        return -1;
    }
    memcpy(req->method, method, strlen(method) + 1);

    /* uri */
    req->uri = malloc(strlen(path) + 1);
    if (req->uri == NULL) {
        return -1;
    }
    memcpy(req->uri, path, strlen(path) + 1);

    /* version */
    req->version = malloc(strlen(version) + 1);
    if (req->version == NULL) {
        return -1;
    }
    memcpy(req->version, version, strlen(version) + 1);

    return 0;
} 

/* read headers and do nothing with it */
int read_http_headers(char *headers) {
    while (headers) {
        /* end of header? */
        if (strncmp(headers, CRLF, 2) == 0) {
            break;
        }

        char *line_end = strstr(headers, CRLF);
        if (!line_end) {
            return -1;  /* incomplete header */
        }

        headers[line_end - headers] = '\0';
        printf("%s\n", headers);

        /* go to next header if present */
        headers = line_end + 2;
    }
    return 0;
}

int parse_http_request(char *msg, http_req *req) {
    char *start_line, *start_line_end;
    char *header_start, *header_end;
    size_t start_line_len;

    memset(req, 0, sizeof(http_req));

    /* get start line */
    start_line_end = strstr(msg, CRLF);
    if (!start_line_end) {
        goto free_req;
    }

    start_line_len = start_line_end - msg;
    start_line = malloc(start_line_len + 1);
    if (!start_line) {
        goto free_req;
    }

    memcpy(start_line, msg, start_line_len);
    start_line[start_line_len] = '\0';

    /* parse start line */
    if (parse_start_line(start_line, req) == -1) {
        goto free_req;
    }
    printf("method: %s\n", req->method);
    printf("uri: %s\n", req->uri);
    printf("version: %s\n", req->version);

    /* read headers */
    header_start = start_line_end + 2;  /* move past '\r\n' */
    header_end = strstr(header_start, "\r\n\r\n");
    if (!header_end) {
        goto free_req; /* end of header not found */
    }

    if (read_http_headers(header_start) == -1) {
        goto free_req;
    }
    return 0;

free_req:
    free(req->method);
    free(req->uri);
    free(req->version);
    return -1;
}

int handle_client(int clientsock) {
    char buf[BUF_SIZE];
    ssize_t bytes_recv = 0;
    http_req req = {0};

    /* receive msg up to buffer size */
    bytes_recv = recv(clientsock, buf + bytes_recv, sizeof(buf), 0);
    if (bytes_recv == -1) {
        return -1;
    }

    if (parse_http_request(buf, &req) == -1) {
        return -1;
    }

    /* cleanup */
    free(req.method);
    free(req.uri);
    free(req.version);

    /* close client socket */
    close(clientsock);
    return 0;
}
