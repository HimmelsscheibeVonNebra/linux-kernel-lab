/* bounds.c — 세 번 보내고 받아 본다: 소켓 종류마다 경계가 다르다
 *   ./bounds stream|dgram|seqpacket [BUFSIZE]      (BUFSIZE 1–64, 기본 64)
 * 자식이 "one" "two" "three"를 write 세 번으로 보내고 끝난 뒤,
 * 부모가 BUFSIZE 크기로 read를 되풀이한다. 비면 기다리지 않는다.
 */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>

int main(int argc, char *argv[])
{
    int type = -1;
    if (argc > 1 && !strcmp(argv[1], "stream"))    type = SOCK_STREAM;
    if (argc > 1 && !strcmp(argv[1], "dgram"))     type = SOCK_DGRAM;
    if (argc > 1 && !strcmp(argv[1], "seqpacket")) type = SOCK_SEQPACKET;
    size_t size = argc > 2 ? strtoul(argv[2], NULL, 10) : 64;
    if (type == -1 || size < 1 || size > 64) {
        fprintf(stderr, "usage: %s stream|dgram|seqpacket [1-64]\n", argv[0]);
        return 2;
    }

    int sv[2];
    if (socketpair(AF_UNIX, type, 0, sv) == -1) {   /* 종류만 바꿔 만든다 */
        perror("socketpair");
        return 1;
    }
    pid_t pid = fork();
    if (pid == -1) { perror("fork"); return 1; }
    if (pid == 0) {                             /* 자식: write 세 번 */
        close(sv[0]);
        const char *msg[] = { "one", "two", "three" };
        for (int i = 0; i < 3; i++) {
            ssize_t w = write(sv[1], msg[i], strlen(msg[i]));
            printf("보냄 %d: write(%zu) → %zd  \"%s\"\n",
                   i + 1, strlen(msg[i]), w, msg[i]);
        }
        fflush(stdout);
        close(sv[1]);
        _exit(0);
    }

    close(sv[1]);
    waitpid(pid, NULL, 0);          /* 자식이 다 보내고 닫은 뒤에 읽는다 */
    char buf[64];
    for (int k = 1; ; k++) {
        ssize_t n = recv(sv[0], buf, size, MSG_DONTWAIT);
        if (n > 0) {
            printf("받음 %d: read(%zu) → %zd  \"%.*s\"\n",
                   k, size, n, (int)n, buf);
        } else if (n == 0) {
            printf("받음 %d: read → 0  끝(EOF): 상대가 닫았다\n", k);
            break;
        } else if (errno == EAGAIN || errno == EWOULDBLOCK) {
            printf("받음 %d: read → -1  EAGAIN: 비었다, 끝은 없다\n", k);
            break;
        } else {
            perror("recv");
            break;
        }
    }
    close(sv[0]);
    return 0;
}
