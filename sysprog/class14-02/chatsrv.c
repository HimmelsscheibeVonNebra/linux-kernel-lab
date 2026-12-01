/* chatsrv.c — 여러 사람이 줄을 주고받는 채팅 서버 (연결마다 스레드)
 *   ./chatsrv [PORT]          (기본 PORT 9200 · 끝내기: Ctrl-C)
 * 약속: 첫 줄은 이름. 그다음 줄은 다른 모두에게 간다. /who 접속자, /quit 나가기
 */
#include <pthread.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "net.h"

#define MAXC 16
static struct { int fd; char name[32]; } clients[MAXC];    /* fd -1: 빈 자리 */
static int count;                                           /* 지금 접속자 수 */
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;    /* 위 둘을 지킨다 */

static void broadcast(const char *msg, int skip)    /* skip을 뺀 모두에게 */
{
    pthread_mutex_lock(&lock);                      /* 목록을 도는 동안 잠근다 */
    for (int i = 0; i < MAXC; i++)
        if (clients[i].fd != -1 && clients[i].fd != skip)
            write_all(clients[i].fd, msg, strlen(msg));
    pthread_mutex_unlock(&lock);
}

static int join(int fd, const char *name, int *now) /* 빈 자리에. 없으면 -1 */
{
    int slot = -1;
    pthread_mutex_lock(&lock);
    for (int i = 0; i < MAXC && slot == -1; i++)
        if (clients[i].fd == -1) slot = i;
    if (slot != -1) {
        clients[slot].fd = fd;
        snprintf(clients[slot].name, sizeof clients[slot].name, "%s", name);
        *now = ++count;
    }
    pthread_mutex_unlock(&lock);
    return slot;
}

static void leave(int slot)
{
    pthread_mutex_lock(&lock);
    clients[slot].fd = -1;
    count--;
    pthread_mutex_unlock(&lock);
}

static void who(int fd)                             /* 접속자 이름을 한 줄로 */
{
    char msg[640] = "* 접속자:";
    pthread_mutex_lock(&lock);
    for (int i = 0; i < MAXC; i++)
        if (clients[i].fd != -1) strcat(strcat(msg, " "), clients[i].name);
    pthread_mutex_unlock(&lock);
    strcat(msg, "\n");
    write_all(fd, msg, strlen(msg));
}

static void *client_main(void *arg)                 /* 한 사람을 맡는 스레드 */
{
    int fd = (int)(intptr_t)arg, now;
    struct linebuf lb = { .fd = fd };
    char name[32], line[512], msg[640];
    if (lb_readline(&lb, name, sizeof name) != 1 || name[0] == '\0') {
        close(fd);                                  /* 이름 없이 떠났다 */
        return NULL;
    }
    int slot = join(fd, name, &now);
    if (slot == -1) {
        write_all(fd, "* 자리가 없다\n", strlen("* 자리가 없다\n"));
        close(fd);
        return NULL;
    }
    fprintf(stderr, "[채팅] %s 들어옴 (fd %d, %d명)\n", name, fd, now);
    snprintf(msg, sizeof msg, "* %s 님이 들어왔다 (%d명)\n", name, now);
    broadcast(msg, -1);

    while (lb_readline(&lb, line, sizeof line) == 1) {
        if (strcmp(line, "/quit") == 0) break;
        if (strcmp(line, "/who") == 0) { who(fd); continue; }
        snprintf(msg, sizeof msg, "[%s] %s\n", name, line);
        broadcast(msg, fd);                         /* 보낸 사람은 빼고 */
    }

    leave(slot);                                    /* 목록에서 먼저 빼고 */
    close(fd);                                      /* 그다음 닫는다 */
    fprintf(stderr, "[채팅] %s 나감\n", name);
    snprintf(msg, sizeof msg, "* %s 님이 나갔다\n", name);
    broadcast(msg, -1);
    return NULL;
}

int main(int argc, char *argv[])
{
    int port = argc > 1 ? atoi(argv[1]) : 9200;
    signal(SIGPIPE, SIG_IGN);                       /* 떠난 사람에게 쓰면 EPIPE */
    for (int i = 0; i < MAXC; i++) clients[i].fd = -1;
    int lfd = tcp_listen(port);
    if (lfd == -1) { perror("tcp_listen"); return 1; }
    fprintf(stderr, "[채팅 %d] 포트 %d\n", (int)getpid(), port);

    for (;;) {
        int fd = accept(lfd, NULL, NULL);
        if (fd == -1) { perror("accept"); continue; }
        pthread_t t;
        if (pthread_create(&t, NULL, client_main, (void *)(intptr_t)fd) != 0) {
            close(fd);
            continue;
        }
        pthread_detach(t);
    }
}
