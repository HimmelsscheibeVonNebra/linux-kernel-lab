/* tcpclient.c — TCP 소켓 클라이언트
 *   echo hello | ./tcpclient [IP [PORT]]     (기본 127.0.0.1 9000)
 * uclient와 같은 일을 한다. 주소만 경로 대신 IPv4 주소와 포트다.
 */
#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <unistd.h>
#include "upper.h"

int main(int argc, char *argv[])
{
    const char *ip = argc > 1 ? argv[1] : "127.0.0.1";
    int port = argc > 2 ? atoi(argv[2]) : 9000;

    int sfd = socket(AF_INET, SOCK_STREAM, 0);              /* ① 만든다 */
    if (sfd == -1) { perror("socket"); return 1; }

    struct sockaddr_in addr = { .sin_family = AF_INET };
    addr.sin_port = htons(port);
    if (inet_pton(AF_INET, ip, &addr.sin_addr) != 1) {      /* 글자 → 4바이트 */
        fprintf(stderr, "IPv4 주소가 아니다: %s\n", ip);
        return 1;
    }
    if (connect(sfd, (struct sockaddr *)&addr, sizeof addr) == -1) {
        perror("connect");                                  /* ② 연결 */
        return 1;
    }
    int rc = talk(sfd);                                     /* ③ 주고받기 */
    close(sfd);                                             /* ④ 닫는다 */
    return rc == 0 ? 0 : 1;
}
