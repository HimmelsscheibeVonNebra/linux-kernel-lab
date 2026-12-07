/* net.h — TCP 서버와 클라이언트가 함께 쓰는 도우미
 *   write_all    n바이트를 다 쓸 때까지 쓴다
 *   tcp_listen   포트 하나에서 기다리는 소켓을 만든다 (모든 주소, SO_REUSEADDR)
 *   tcp_connect  호스트 이름과 포트로 연결한다 (getaddrinfo)
 *   lb_readline  스트림에서 한 줄('\n'까지)씩 꺼낸다 — 경계를 줄로 정한다
 */
#ifndef NET_H
#define NET_H
#include <errno.h>
#include <netdb.h>
#include <netinet/in.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

static inline int write_all(int fd, const char *buf, size_t n)
{
    while (n > 0) {
        ssize_t w = write(fd, buf, n);
        if (w == -1) { if (errno == EINTR) continue; return -1; }
        buf += w; n -= (size_t)w;
    }
    return 0;
}

static inline int tcp_listen(int port)
{
    int lfd = socket(AF_INET, SOCK_STREAM, 0);
    if (lfd == -1) return -1;
    int on = 1;
    setsockopt(lfd, SOL_SOCKET, SO_REUSEADDR, &on, sizeof on);
    struct sockaddr_in a = { .sin_family = AF_INET, .sin_port = htons(port),
                             .sin_addr.s_addr = htonl(INADDR_ANY) };
    if (bind(lfd, (struct sockaddr *)&a, sizeof a) == -1
        || listen(lfd, 16) == -1) {
        close(lfd);
        return -1;
    }
    return lfd;
}

/* 이름 → 주소: getaddrinfo가 준 후보를 차례로 connect해 본다 */
static inline int tcp_connect(const char *host, const char *port)
{
    struct addrinfo hints = { .ai_family = AF_UNSPEC,        /* IPv4 · IPv6 */
                              .ai_socktype = SOCK_STREAM };
    struct addrinfo *res, *p;
    int err = getaddrinfo(host, port, &hints, &res);
    if (err) {
        fprintf(stderr, "getaddrinfo: %s\n", gai_strerror(err));
        return -1;
    }
    int fd = -1;
    for (p = res; p != NULL; p = p->ai_next) {         /* 후보를 차례로 */
        fd = socket(p->ai_family, p->ai_socktype, p->ai_protocol);
        if (fd == -1) continue;
        if (connect(fd, p->ai_addr, p->ai_addrlen) == 0) break;
        close(fd);
        fd = -1;
    }
    if (fd == -1) perror("connect");                    /* 마지막 후보의 오류 */
    freeaddrinfo(res);
    return fd;
}

/* 받은 바이트를 모아 두는 상자. 연결마다 하나씩 둔다 */
struct linebuf { int fd; size_t len; long reads; char buf[1024]; };

/* line에 한 줄을 넣는다('\n'은 뺀다). 1: 한 줄, 0: 끝(EOF), -1: 오류 */
static inline int lb_readline(struct linebuf *lb, char *line, size_t size)
{
    for (;;) {
        char *nl = memchr(lb->buf, '\n', lb->len);
        size_t n = nl ? (size_t)(nl - lb->buf) : lb->len;
        if (nl || lb->len == sizeof lb->buf) {          /* 한 줄이 모였다 */
            size_t c = n < size - 1 ? n : size - 1;
            memcpy(line, lb->buf, c);
            line[c] = '\0';
            size_t used = nl ? n + 1 : n;
            lb->len -= used;
            memmove(lb->buf, lb->buf + used, lb->len);  /* 남은 바이트를 앞으로 */
            return 1;
        }
        size_t room = sizeof lb->buf - lb->len;         /* 1 이상 1024 이하 */
        if (room == 0 || room > sizeof lb->buf) return -1;
        ssize_t r = read(lb->fd, lb->buf + lb->len, room);
        if (r == -1) { if (errno == EINTR) continue; return -1; }
        lb->reads++;
        if (r == 0) {                           /* 끝: 남은 조각은 한 줄로 */
            if (lb->len == 0) return 0;
            memcpy(line, lb->buf, lb->len < size - 1 ? lb->len : size - 1);
            line[lb->len < size - 1 ? lb->len : size - 1] = '\0';
            lb->len = 0;
            return 1;
        }
        lb->len += (size_t)r;
    }
}
#endif
