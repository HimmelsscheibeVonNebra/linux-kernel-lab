/* echocli.c — 줄 단위 TCP 클라이언트: 한 줄 보내고 한 줄 받는다
 *   echo hello | ./echocli [HOST [PORT]]      (기본 localhost 9100)
 * HOST는 이름(localhost, w14lab)이어도 주소(127.0.0.1)여도 된다.
 */
#include <stdio.h>
#include <string.h>
#include "net.h"

int main(int argc, char *argv[])
{
    const char *host = argc > 1 ? argv[1] : "localhost";
    const char *port = argc > 2 ? argv[2] : "9100";
    int fd = tcp_connect(host, port);               /* getaddrinfo → connect */
    if (fd == -1) return 1;

    struct linebuf lb = { .fd = fd };
    char line[512], reply[600];
    while (fgets(line, sizeof line - 1, stdin)) {     /* '\n' 붙일 자리 1 */
        if (!strchr(line, '\n')) strcat(line, "\n");    /* 줄바꿈으로 끝낸다 */
        if (write_all(fd, line, strlen(line)) == -1) { perror("write"); break; }
        int r = lb_readline(&lb, reply, sizeof reply);  /* 답 한 줄 */
        if (r != 1) { fprintf(stderr, "서버가 연결을 닫았다\n"); break; }
        printf("%s\n", reply);
    }
    close(fd);
    return 0;
}
