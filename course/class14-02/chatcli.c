/* chatcli.c — 채팅 클라이언트: 키보드와 소켓, 두 입력을 스레드 둘이 맡는다
 *   ./chatcli NAME [HOST [PORT]]      (기본 HOST localhost, PORT 9200)
 * 메인 스레드: 키보드 → 서버      받는 스레드: 서버 → 화면
 */
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "net.h"

static void *receiver(void *arg)                    /* 서버 → 화면 */
{
    struct linebuf lb = { .fd = (int)(intptr_t)arg };
    char line[1024];
    while (lb_readline(&lb, line, sizeof line) == 1) {
        printf("%s\n", line);
        fflush(stdout);
    }
    printf("* 서버와 연결이 끊어졌다\n");
    fflush(stdout);
    _exit(0);           /* 메인도 끝난다. exit()는 stdin을 쥔 메인을 기다리다 멈춘다 */
}

int main(int argc, char *argv[])
{
    if (argc < 2) {
        fprintf(stderr, "usage: %s NAME [HOST [PORT]]\n", argv[0]);
        return 2;
    }
    const char *host = argc > 2 ? argv[2] : "localhost";
    const char *port = argc > 3 ? argv[3] : "9200";
    int fd = tcp_connect(host, port);
    if (fd == -1) return 1;

    char line[512];
    snprintf(line, sizeof line, "%s\n", argv[1]);   /* 약속: 첫 줄은 이름 */
    write_all(fd, line, strlen(line));

    pthread_t t;
    pthread_create(&t, NULL, receiver, (void *)(intptr_t)fd);
    while (fgets(line, sizeof line, stdin))     /* 키보드 → 서버 */
        if (write_all(fd, line, strlen(line)) == -1) break;
    shutdown(fd, SHUT_WR);                      /* 보낼 것은 끝, 받기는 계속 */
    pthread_join(t, NULL);                      /* 서버가 닫을 때까지 */
    return 0;
}
