#include "../../../Utils/csapp.c"

/*
* tiny.c - A simple, iterative HTTP/1.0 Web server that uses the
*
GET method to serve static and dynamic content.
*/
// #include "csapp.h"

typedef enum {
    GET,
    HEAD,
    POST,
    UNKNOWN
} http_method;

void doit(int fd);
uint32_t read_requesthdrs(rio_t *rp);
int parse_uri(char *uri, char *filename, char *cgiargs);
void serve_static(int fd, char *filename, int filesize, http_method method_code);
void get_filetype(char *filename, char *filetype);
void serve_dynamic(int fd, char *filename, char *cgiargs, http_method method_code);
void clienterror(int fd, char *cause, char *errnum, char *shortmsg, char *longmsg);
void handler(int sig);
void pipe_handler(int sig);
http_method get_http_method(const char* method);

http_method get_http_method(const char* method) {
    if (strncasecmp(method, "GET", sizeof("GET")) == 0)
        return GET;

    if (strncasecmp(method, "HEAD", sizeof("HEAD")) == 0)
        return HEAD;

    if (strncasecmp(method, "POST", sizeof("POST")) == 0)
        return POST;

    return UNKNOWN;
}

int main(int argc, char **argv)
{
    int listenfd, connfd, port, clientlen;
    struct sockaddr_in clientaddr;

    Signal(SIGCHLD, handler);
    Signal(SIGPIPE, pipe_handler);

    // 11.6 2. Use your favorite browser to make a request to Tiny for static content. Capture the output from Tiny in a ﬁle.
    setvbuf(stdout, NULL, _IOLBF, 0);
    
    /* Check command line args */
    if (argc != 2) {
        fprintf(stderr, "usage: %s <port>\n", argv[0]);
        exit(1);
    }
    port = atoi(argv[1]);
    if (port == 0) {
        fprintf(stderr, "usage: %s <port>\n", argv[0]);
        exit(1);
    }

    char *port_ptr = argv[1];

    listenfd = Open_listenfd(port_ptr);
    while (1) {
        clientlen = sizeof(clientaddr);
        connfd = Accept(listenfd, (SA *)&clientaddr, &clientlen);
        doit(connfd);
        Close(connfd);
    }
}

void doit(int fd)
{
    int is_static;
    struct stat sbuf;
    char buf[MAXLINE], method[MAXLINE], uri[MAXLINE], version[MAXLINE];
    char filename[MAXLINE], cgiargs[MAXLINE];
    rio_t rio;
    http_method method_code = UNKNOWN;

    /* Read request line and headers */
    Rio_readinitb(&rio, fd);
    Rio_readlineb(&rio, buf, MAXLINE);
    sscanf(buf, "%s %s %s", method, uri, version);
    // 11.6 1. Modify Tiny so that it echoes every request line and request header. 
    printf("Request: %s %s %s\n", method, uri, version);

    method_code = get_http_method(method);
    
    if (method_code == UNKNOWN) {
        clienterror(fd, method, "501", "Not Implemented", "Tiny does not implement this method");
        return;
    }
    uint32_t content_length = read_requesthdrs(&rio);

    /* Parse URI from GET request */
    is_static = parse_uri(uri, filename, cgiargs);
    if (stat(filename, &sbuf) < 0) {
        clienterror(fd, filename, "404", "Not found", "Tiny couldn't find this file");
        return;
    }

    if (method_code == POST) {
        Rio_readnb(&rio, cgiargs, content_length); // get body content
        cgiargs[content_length] = '\0';
    }

    if (is_static) { /* Serve static content */
        if (!(S_ISREG(sbuf.st_mode)) || !(S_IRUSR & sbuf.st_mode)) {
            clienterror(fd, filename, "403", "Forbidden", "Tiny couldn't read the file");
            return;
        }
        if (method_code == POST) {
            clienterror(fd, filename, "501", "Not Implemented", "static content does not support POST");
            return;
        }
        serve_static(fd, filename, sbuf.st_size, method_code);
    }
    else { /* Serve dynamic content */
        if (!(S_ISREG(sbuf.st_mode)) || !(S_IXUSR & sbuf.st_mode)) {
            clienterror(fd, filename, "403", "Forbidden", "Tiny couldn't run the CGI program");
            return;
        }
        serve_dynamic(fd, filename, cgiargs, method_code);
    }
}

void clienterror(int fd, char *cause, char *errnum, char *shortmsg, char *longmsg)
{
    char buf[MAXLINE], body[MAXBUF];
    unsigned body_length = 0;

    /* Build the HTTP response body */
    body_length += snprintf(body + body_length, sizeof(body) - body_length, "<html><title>Tiny Error</title>");
    body_length += snprintf(body + body_length, sizeof(body) - body_length, "<body bgcolor=""ffffff"">\r\n");
    body_length += snprintf(body + body_length, sizeof(body) - body_length, "<h1>%s: %s</h1>\r\n", errnum, shortmsg);
    body_length += snprintf(body + body_length, sizeof(body) - body_length, "<p>%s: %s</p>\r\n", longmsg, cause);
    body_length += snprintf(body + body_length, sizeof(body) - body_length, "<hr><em>The Tiny Web server</em>\r\n");

    /* Print the HTTP response */
    unsigned buf_length = 0;
    buf_length += snprintf(buf + buf_length, sizeof(buf) - buf_length, "HTTP/1.0 %s %s\r\n", errnum, shortmsg);
    Rio_writen(fd, buf, strlen(buf));
    buf_length += snprintf(buf + buf_length, sizeof(buf) - buf_length, "Content-type: text/html\r\n");
    Rio_writen(fd, buf, strlen(buf));
    buf_length += snprintf(buf + buf_length, sizeof(buf) - buf_length, "Content-length: %d\r\n\r\n", (int)strlen(body));
    Rio_writen(fd, buf, strlen(buf));
    Rio_writen(fd, body, strlen(body));
}

uint32_t read_requesthdrs(rio_t *rp)
{
    char buf[MAXLINE];
    uint32_t content_length = 0;

    Rio_readlineb(rp, buf, MAXLINE);
    while(strcmp(buf, "\r\n")) {
        Rio_readlineb(rp, buf, MAXLINE);
        printf("%s", buf);

        char *pos = strstr(buf, "Content-Length: ");
        if (pos != NULL) {
            const char *content_length_string = &buf[sizeof("Content-Length:")];
            content_length = atoi(content_length_string);
        }
    }
    return content_length;
}

int parse_uri(char *uri, char *filename, char *cgiargs)
{
    char *ptr;

    if (!strstr(uri, "cgi-bin")) { /* Static content */
        strcpy(cgiargs, "");
        strcpy(filename, ".");
        strcat(filename, uri);
        if (uri[strlen(uri)-1] == '/')
            strcat(filename, "home.html");
        return 1;
    }
    else { /* Dynamic content */
        ptr = index(uri, '?');
        if (ptr) {
            strcpy(cgiargs, ptr+1);
            *ptr = '\0';
        }
        else
            strcpy(cgiargs, "");

        strcpy(filename, ".");
        strcat(filename, uri);
        return 0;
    }
}

void serve_static(int fd, char *filename, int filesize, http_method method_code)
{
    int srcfd;
    char *srcp, filetype[MAXLINE], buf[MAXBUF];
    unsigned buf_length = 0;

    /* Send response headers to client */
    get_filetype(filename, filetype);
    buf_length += snprintf(buf + buf_length, sizeof(buf) - buf_length, "HTTP/1.0 200 OK\r\n");
    buf_length += snprintf(buf + buf_length, sizeof(buf) - buf_length, "Server: Tiny Web Server\r\n");
    buf_length += snprintf(buf + buf_length, sizeof(buf) - buf_length, "Content-length: %d\r\n", filesize);
    buf_length += snprintf(buf + buf_length, sizeof(buf) - buf_length, "Content-type: %s\r\n\r\n", filetype);
    Rio_writen(fd, buf, strlen(buf));

    if (method_code == HEAD)
        return;

    /* Send response body to client */
    srcfd = Open(filename, O_RDONLY, 0);
    // 11.9
    srcp = malloc(filesize + 1);
    srcp[filesize] = '\0';
    rio_readn(srcfd, srcp, filesize);
    
    Close(srcfd);
    Rio_writen(fd, srcp, filesize);
    free(srcp);
}

/*
* get_filetype - derive file type from file name
*/
void get_filetype(char *filename, char *filetype)
{
    if (strstr(filename, ".html"))
        strcpy(filetype, "text/html");
    else if (strstr(filename, ".gif"))
        strcpy(filetype, "image/gif");
    else if (strstr(filename, ".jpg"))
        strcpy(filetype, "image/jpeg");
    // 11.7
    else if (strstr(filename, ".mpg"))
        strcpy(filetype, "video/mpeg");
    else
        strcpy(filetype, "text/plain");
}

void serve_dynamic(int fd, char *filename, char *cgiargs, http_method method_code)
{
    char buf[MAXLINE], *emptylist[] = { NULL };

    /* Return first part of HTTP response */
    unsigned buf_length = 0;
    buf_length += snprintf(buf + buf_length, sizeof(buf) - buf_length, "HTTP/1.0 200 OK\r\n");
    Rio_writen(fd, buf, strlen(buf));
    buf_length += snprintf(buf + buf_length, sizeof(buf) - buf_length, "Server: Tiny Web Server\r\n");
    Rio_writen(fd, buf, strlen(buf));
    
    if (method_code == HEAD)
    return;
    
    if (Fork() == 0) { /* child */
        /* Real server would set all CGI vars here */
        setenv("QUERY_STRING", cgiargs, 1);
        Dup2(fd, STDOUT_FILENO);    /* Redirect stdout to client */
        Execve(filename, emptylist, environ); /* Run CGI program */
    }
}

// 11.8
void handler(int sig)
{
    (void)sig;
    pid_t pid;
    printf("SIGCHLD received\n");

    while (pid = waitpid(-1, NULL, WNOHANG) > 0) {
        printf("Reaped a child process, pid: [%d]\n", pid);
    }
}

// 11.13
void pipe_handler(int sig)
{
    (void)sig;
    printf("SIGPIPE received\n");
}
