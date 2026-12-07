/* echo.h — 줄 단위 메아리: 받은 줄마다 "#번호 줄"을 돌려준다 (echosrv · thsrv)
 * 번호는 연결마다 1부터 센다. 버퍼와 번호는 이 함수의 지역 변수라서,
 * 스레드마다 따로 생긴다(2부).
 */
#ifndef ECHO_H
#define ECHO_H
#include "net.h"

static inline void serve_echo(int cfd, int id)
{
    struct linebuf lb = { .fd = cfd };              /* 이 연결의 버퍼 */
    int count = 0;                                  /* 이 연결의 줄 번호 */
    char line[512], reply[600];
    while (lb_readline(&lb, line, sizeof line) == 1) {
        int n = snprintf(reply, sizeof reply, "#%d %s\n", ++count, line);
        if (write_all(cfd, reply, (size_t)n) == -1) break;
    }
    fprintf(stderr, "[서버] 연결 %d: 줄 %d개, read %ld번, 닫음\n",
            id, count, lb.reads);
}
#endif
