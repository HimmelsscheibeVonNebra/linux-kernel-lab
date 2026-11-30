/* sockpair.c — 소켓 한 쌍으로 부모와 자식이 양쪽으로 주고받는다
 *   ./sockpair
 * 파이프는 한 방향이라 주고받으려면 두 개가 필요했다. 소켓 쌍은 하나로 된다.
 */
#include <stdio.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>

static void show(const char *who, int fd)   /* fd가 무엇인지 /proc에서 본다 */
{
    char path[64], link[64];
    snprintf(path, sizeof path, "/proc/self/fd/%d", fd);
    ssize_t n = readlink(path, link, sizeof link - 1);
    if (n > 0) { link[n] = '\0'; printf("%s fd %d → %s\n", who, fd, link); }
}

int main(void)
{
    int sv[2];                                  /* 연결된 두 끝 */
    if (socketpair(AF_UNIX, SOCK_STREAM, 0, sv) == -1) {
        perror("socketpair");
        return 1;
    }
    show("[부모]", sv[0]);
    show("[부모]", sv[1]);
    fflush(stdout);                 /* fork 전에 비운다(버퍼 복사 방지) */
    pid_t pid = fork();
    if (pid == -1) { perror("fork"); return 1; }
    if (pid == 0) {                             /* 자식: sv[1]만 쓴다 */
        close(sv[0]);
        char buf[32];
        ssize_t n = read(sv[1], buf, sizeof buf - 1);
        buf[n > 0 ? n : 0] = '\0';
        printf("[자식 %d] 받음: %s\n", (int)getpid(), buf);
        fflush(stdout);
        if (write(sv[1], "pong", 4) != 4) perror("write"); /* 같은 fd로 답 */
        close(sv[1]);
        _exit(0);
    }

    close(sv[1]);                               /* 부모: sv[0]만 쓴다 */
    if (write(sv[0], "ping", 4) != 4) perror("write");
    char buf[32];
    ssize_t n = read(sv[0], buf, sizeof buf - 1);   /* 같은 fd로 읽는다 */
    buf[n > 0 ? n : 0] = '\0';
    printf("[부모 %d] 받음: %s\n", (int)getpid(), buf);
    close(sv[0]);
    waitpid(pid, NULL, 0);
    return 0;
}
