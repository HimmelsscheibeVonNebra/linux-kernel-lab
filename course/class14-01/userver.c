/* userver.c — 유닉스 도메인 스트림 소켓 서버: 받은 글자를 대문자로 돌려준다
 *   ./userver [PATH]          (기본 PATH: w14.sock · 끝내기: Ctrl-C)
 * 연결 하나를 끝까지 맡고 나서 다음 연결을 받는다(반복 서버).
 */
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include "upper.h"

int main(int argc, char *argv[])
{
    const char *path = argc > 1 ? argv[1] : "w14.sock";
    signal(SIGPIPE, SIG_IGN);       /* 떠난 상대에게 쓰면 죽지 않고 EPIPE */

    int lfd = socket(AF_UNIX, SOCK_STREAM, 0);              /* ① 만든다 */
    if (lfd == -1) { perror("socket"); return 1; }

    struct sockaddr_un addr = { .sun_family = AF_UNIX };
    if (strlen(path) >= sizeof addr.sun_path) {
        fprintf(stderr, "경로가 너무 길다: %s\n", path);
        return 1;
    }
    strcpy(addr.sun_path, path);
    unlink(path);                   /* 지난 실행이 남긴 소켓 파일을 지운다 */
    if (bind(lfd, (struct sockaddr *)&addr, sizeof addr) == -1) {
        perror("bind");                                     /* ② 이름 */
        return 1;
    }
    if (listen(lfd, 5) == -1) { perror("listen"); return 1; }   /* ③ 듣기 */
    fprintf(stderr, "[서버 %d] %s 에서 기다림\n", (int)getpid(), path);

    for (int n = 1; ; n++) {
        int cfd = accept(lfd, NULL, NULL);                  /* ④ 받기 */
        if (cfd == -1) { perror("accept"); continue; }
        fprintf(stderr, "[서버] 연결 %d: fd %d\n", n, cfd);
        long total = serve_upper(cfd);                      /* ⑤ 주고받기 */
        close(cfd);
        fprintf(stderr, "[서버] 연결 %d: %ld바이트, 닫음\n", n, total);
    }
}
