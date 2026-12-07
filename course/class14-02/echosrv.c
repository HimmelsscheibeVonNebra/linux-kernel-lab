/* echosrv.c — 줄 단위 TCP 메아리 서버 (반복 서버: 한 번에 한 연결)
 *   ./echosrv [PORT]          (기본 PORT 9100 · 끝내기: Ctrl-C)
 */
#include <arpa/inet.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include "echo.h"

int main(int argc, char *argv[])
{
    int port = argc > 1 ? atoi(argv[1]) : 9100;
    signal(SIGPIPE, SIG_IGN);
    int lfd = tcp_listen(port);                     /* socket · bind · listen */
    if (lfd == -1) { perror("tcp_listen"); return 1; }
    fprintf(stderr, "[서버 %d] 포트 %d (반복 서버)\n", (int)getpid(), port);

    for (int id = 1; ; id++) {
        struct sockaddr_in peer;
        socklen_t len = sizeof peer;
        int cfd = accept(lfd, (struct sockaddr *)&peer, &len);
        if (cfd == -1) { perror("accept"); continue; }
        char ip[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &peer.sin_addr, ip, sizeof ip);
        fprintf(stderr, "[서버] 연결 %d: %s:%d\n", id, ip, ntohs(peer.sin_port));
        serve_echo(cfd, id);                /* 이 연결이 끝나야 돌아온다 */
        close(cfd);
    }
}
