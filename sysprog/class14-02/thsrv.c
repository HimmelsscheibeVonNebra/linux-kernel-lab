/* thsrv.c — echosrv와 같은 일을 연결마다 스레드 하나로 한다 (동시에 여럿)
 *   ./thsrv [PORT]            (기본 PORT 9100 · 끝내기: Ctrl-C)
 */
#define _GNU_SOURCE
#include <pthread.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "echo.h"

static int next_id, active;                         /* 모든 스레드가 함께 본다 */
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;

static void *client_main(void *arg)                 /* 연결 하나를 맡는 스레드 */
{
    int cfd = (int)(intptr_t)arg;                   /* fd를 값으로 받았다 */
    pthread_mutex_lock(&lock);
    int id = ++next_id, now = ++active;
    pthread_mutex_unlock(&lock);
    fprintf(stderr, "[서버] 연결 %d: 스레드 %d, 지금 %d명\n",
            id, (int)gettid(), now);
    serve_echo(cfd, id);                            /* echosrv와 같은 함수 */
    close(cfd);
    pthread_mutex_lock(&lock);
    active--;
    pthread_mutex_unlock(&lock);
    return NULL;                                    /* 스레드가 끝난다 */
}

int main(int argc, char *argv[])
{
    int port = argc > 1 ? atoi(argv[1]) : 9100;
    signal(SIGPIPE, SIG_IGN);
    int lfd = tcp_listen(port);
    if (lfd == -1) { perror("tcp_listen"); return 1; }
    fprintf(stderr, "[서버 %d] 포트 %d (연결마다 스레드)\n", (int)getpid(), port);

    for (;;) {
        int cfd = accept(lfd, NULL, NULL);
        if (cfd == -1) { perror("accept"); continue; }
        pthread_t t;
        if (pthread_create(&t, NULL, client_main, (void *)(intptr_t)cfd) != 0) {
            fprintf(stderr, "스레드를 만들지 못했다\n");
            close(cfd);
            continue;
        }
        pthread_detach(t);                          /* join하지 않는다 */
    }                                       /* 메인은 바로 다음 accept로 */
}
