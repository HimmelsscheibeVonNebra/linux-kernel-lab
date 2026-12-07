/* upper.h — 대문자 서버와 클라이언트가 함께 쓰는 함수
 * 약속: 클라이언트가 보낸 바이트를 서버가 대문자로 바꿔 같은 길이로 돌려준다.
 * 주소를 만드는 부분만 프로그램마다 다르고(유닉스 도메인 · TCP),
 * 연결된 뒤의 일은 이 함수들이 한다 (userver uclient tcpserver tcpclient).
 */
#ifndef UPPER_H
#define UPPER_H
#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

/* 짧은 쓰기 · 짧은 읽기: n바이트를 다 옮길 때까지 되풀이한다 */
static inline int write_all(int fd, const char *buf, size_t n)
{
    while (n > 0) {
        ssize_t w = write(fd, buf, n);
        if (w == -1) { if (errno == EINTR) continue; return -1; }
        buf += w; n -= (size_t)w;
    }
    return 0;
}
static inline ssize_t read_all(int fd, char *buf, size_t n)  /* 닫히면 0 */
{
    size_t got = 0;
    while (got < n) {
        ssize_t r = read(fd, buf + got, n - got);
        if (r == -1) { if (errno == EINTR) continue; return -1; }
        if (r == 0) return 0;                   /* 끝(EOF): 상대가 닫았다 */
        got += (size_t)r;
    }
    return (ssize_t)got;
}

/* 서버: 연결 하나를 맡는다. 받은 만큼 대문자로 돌려주고, 상대가 닫으면 끝 */
static inline long serve_upper(int cfd)
{
    char buf[256];
    long total = 0;
    ssize_t n;
    while ((n = read(cfd, buf, sizeof buf)) > 0) {
        fprintf(stderr, "[서버]   받음 %zd바이트\n", n);
        for (ssize_t i = 0; i < n; i++)
            buf[i] = (char)toupper((unsigned char)buf[i]);
        if (write_all(cfd, buf, (size_t)n) == -1) { perror("write"); break; }
        total += n;
    }
    if (n == -1) perror("read");
    return total;
}

/* 클라이언트: 표준 입력의 줄을 하나씩 보내고, 보낸 만큼 답을 받아 출력한다 */
static inline int talk(int sfd)
{
    char line[256], reply[256];
    while (fgets(line, sizeof line, stdin)) {
        size_t len = strlen(line);
        if (write_all(sfd, line, len) == -1) { perror("write"); return -1; }
        ssize_t r = read_all(sfd, reply, len);  /* 경계가 없으니 길이로 센다 */
        if (r == -1) { perror("read"); return -1; }
        if (r == 0) { fprintf(stderr, "서버가 연결을 닫았다\n"); return -1; }
        fwrite(reply, 1, len, stdout);
        fflush(stdout);
    }
    return 0;
}
#endif
