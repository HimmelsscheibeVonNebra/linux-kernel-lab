/* tcpserver.c — TCP 소켓 서버: userver와 같은 일을 IP 주소와 포트로 한다
 *   ./tcpserver [PORT]         (기본 PORT: 9000 · 끝내기: Ctrl-C)
 * 연결된 뒤의 일(serve_upper)은 userver와 똑같다. 바뀐 것은 주소뿐이다.
 */
#include <arpa/inet.h>
#include <netinet/in.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <unistd.h>
#include "upper.h"

int main(int argc, char *argv[])
{
    int port = argc > 1 ? atoi(argv[1]) : 9000;
    signal(SIGPIPE, SIG_IGN);

    int lfd = socket(AF_INET, SOCK_STREAM, 0);      /* ① AF_UNIX → AF_INET */
    if (lfd == -1) { perror("socket"); return 1; }
    int on = 1;                     /* 방금 끝낸 서버의 포트도 바로 다시 쓴다 */
    setsockopt(lfd, SOL_SOCKET, SO_REUSEADDR, &on, sizeof on);

    struct sockaddr_in addr = { .sin_family = AF_INET };
    addr.sin_port = htons(port);                    /* 네트워크 바이트 순서 */
    addr.sin_addr.s_addr = htonl(INADDR_ANY);       /* 이 컴퓨터의 모든 주소 */
    if (bind(lfd, (struct sockaddr *)&addr, sizeof addr) == -1) {
        perror("bind");                             /* ② 이름: IP + 포트 */
        return 1;
    }
    if (listen(lfd, 5) == -1) { perror("listen"); return 1; }
    fprintf(stderr, "[서버 %d] 포트 %d 에서 기다림\n", (int)getpid(), port);

    for (int n = 1; ; n++) {
        struct sockaddr_in peer;                    /* 누가 왔는지 받는다 */
        socklen_t len = sizeof peer;
        int cfd = accept(lfd, (struct sockaddr *)&peer, &len);
        if (cfd == -1) { perror("accept"); continue; }
        char ip[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &peer.sin_addr, ip, sizeof ip);
        fprintf(stderr, "[서버] 연결 %d: %s:%d, fd %d\n",
                n, ip, ntohs(peer.sin_port), cfd);
        long total = serve_upper(cfd);              /* userver와 같은 줄 */
        close(cfd);
        fprintf(stderr, "[서버] 연결 %d: %ld바이트, 닫음\n", n, total);
    }
}
