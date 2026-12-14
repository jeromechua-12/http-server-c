#include <stdio.h>
#include <stdlib.h>
#include "handle_req.h"
#include <string.h>
#include <strings.h>
#include <sys/socket.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include "util.h"

#define BUF_SIZE 4096
#define CRLF "\r\n"
#define INDEX_FILEPATH "index.html"

/* simple HTTP request struct */
typedef struct http_req {
    char *method;
    char *uri;
    char *protocol;
} http_req;

/* handler function pointer */
typedef void (*handler_fn)(int clientsock);

/* route struct */
typedef struct route {
    const char *method;
    const char *uri;
    handler_fn handler;
} route;

/* function prototypes */
int parse_start_line(char *start_line, http_req *req);
int read_http_headers(char *header_start); 
int parse_http_request(char *msg, http_req *req);
handler_fn find_route(const http_req *req);
void handle_index(int clientsock);
int write_error(int clientsock, uint status_code, const char *reason, const char *msg);

/* fixed routers in server for simplicity */
const struct route routes[] = {
    { "GET", "/", handle_index }
};
#define NUM_ROUTES sizeof(routes) / sizeof(routes[0])


void handle_client(int clientsock) {
    char buf[BUF_SIZE];
    ssize_t bytes_recv = 0;
    http_req req = {0};

    /* receive msg up to buffer size */
    bytes_recv = recv(clientsock, buf + bytes_recv, sizeof(buf), 0);
    if (bytes_recv == 0) { /* client close connectin */
        close(clientsock); 
    }
    if (bytes_recv == -1) {
        close(clientsock);
    }

    if (parse_http_request(buf, &req) == -1) {
        /* bad request */
        write_error(clientsock, 400, "Bad Request", "URI not found.");
        free(req.method);
        free(req.uri);
        free(req.protocol);
        return;
    }

    /* find route */
    handler_fn fn = find_route(&req);
    if (!fn) {
        /* bad request */
        write_error(clientsock, 400, "Bad Request", "Method/path not found.");
        free(req.method);
        free(req.uri);
        free(req.protocol);
        return;
    }

    fn(clientsock);

    /* cleanup */
    free(req.method);
    free(req.uri);
    free(req.protocol);
}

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
    req->protocol = malloc(strlen(version) + 1);
    if (req->protocol == NULL) {
        return -1;
    }
    memcpy(req->protocol, version, strlen(version) + 1);

    return 0;
} 

/* read headers and do nothing with it */
int read_http_headers(char *header_start) {
    while (header_start) {
        /* end of header? */
        if (strncmp(header_start, CRLF, 2) == 0) {
            break;
        }

        char *line_end = strstr(header_start, CRLF);
        if (!line_end) {
            return -1;  /* incomplete header */
        }

        header_start[line_end - header_start] = '\0';
        printf("%s\n", header_start);

        /* go to next header if present */
        header_start = line_end + 2;
    }
    printf("\n");
    return 0;
}

/* return the handler function of the current request if method and uri match */
handler_fn find_route(const http_req *req) {
    for (size_t i = 0; i < NUM_ROUTES; i++) {
        if (strcmp(routes[i].method, req->method) != 0) {
            continue;
        }
        if (strcmp(routes[i].uri, req->uri) == 0) {
            return routes[i].handler;
        }
    }
    return NULL;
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
    printf("version: %s\n", req->protocol);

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
return -1;
free_req:
    free(req->method);
    free(req->uri);
    free(req->protocol);
    return -1;
}

/* server static index.html file */
void handle_index(int clientsock) {
    int fd;
    struct stat statbuf;
    char header[512], body[BUF_SIZE], *filename = INDEX_FILEPATH;
    long filesize;

    /* get file info */
    if (stat(filename, &statbuf) == -1) {
        /* server error */
    }

    /* check permission */
    if (!(statbuf.st_mode & S_IRUSR)) {
        /* no permission error */
    } 

    /* get filesize */
    filesize = (long)statbuf.st_size;

    /* send response header */
    snprintf(header, sizeof(header),
             "HTTP/1.1 200 OK\r\n"
             "Content-Type: text/html\r\n"
             "Content-Length: %ld\r\n"
             "Connection: keep-alive\r\n"
             "\r\n",
             filesize
    );

    if (write_all(clientsock, header, strlen(header)) == -1) {
        /* server error */
    }

    /* write file to body */
    fd = open(filename, O_RDONLY);
    while (1) {
        ssize_t nread = read(fd, body, sizeof(body));
        if (nread == -1) {
            /* server error */
            write_error(clientsock, 500, "Internal Server Error", "");
        } else if (nread == 0) {
            break;
        }
        if (write_all(clientsock, body, nread) == -1) {
            /* server error */
            write_error(clientsock, 500, "Internal Server Error", "");
        }
    }
}

int write_error(int clientsock, unsigned int status_code, const char *reason, const char *msg) {
    char header[BUF_SIZE], body[BUF_SIZE];
    int body_len = 0;

    /* build body */
    body_len = snprintf(body, sizeof(body),
        "<!DOCTYPE html>\n"
        "<html lang=\"en\">\n"
        "<head>\n"
        "  <meta charset=\"UTF-8\">\n"
        "  <title>%u %s</title>\n"
        "</head>\n"
        "<body>\n"
        "  <h1>%u %s</h1>\n"
        "  <p>%s</p>\n"
        "</body>\n"
        "</html>\n",
        status_code, reason, status_code, reason, msg);
    if (body_len < 0 || (size_t)body_len >= sizeof(body)) {
        return -1;
    }

    int header_len = snprintf(header, sizeof(header),
        "HTTP/1.1 %u %s\r\n"
        "Content-Type: text/html; charset=utf-8\r\n"
        "Content-Length: %u\r\n"
        "Connection: close\r\n"
        "\r\n",
        status_code, reason, body_len);
    if (header_len < 0 || (size_t)header_len >= sizeof(header))
        return -1;

    if (write_all(clientsock, header, header_len) == -1)
        return -1;
    if (body_len > 0 && write_all(clientsock, body, body_len) == -1)
        return -1;

    return 0;
}
