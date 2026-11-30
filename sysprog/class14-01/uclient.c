/* uclient.c — 유닉스 도메인 스트림 소켓 클라이언트
 *   echo hello | ./uclient [PATH]     (기본 PATH: w14.sock)
 * 표준 입력의 줄을 서버에 보내고, 돌아온 답을 표준 출력에 쓴다.
 */
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include "upper.h"

int main(int argc, char *argv[])
{
    const char *path = argc > 1 ? argv[1] : "w14.sock";

    int sfd = socket(AF_UNIX, SOCK_STREAM, 0);              /* ① 만든다 */
    if (sfd == -1) { perror("socket"); return 1; }

    struct sockaddr_un addr = { .sun_family = AF_UNIX };
    strncpy(addr.sun_path, path, sizeof addr.sun_path - 1);
    if (connect(sfd, (struct sockaddr *)&addr, sizeof addr) == -1) {
        perror("connect");                                  /* ② 연결 */
        return 1;
    }
    int rc = talk(sfd);                                     /* ③ 주고받기 */
    close(sfd);                     /* ④ 닫는다 → 서버의 read가 0을 받는다 */
    return rc == 0 ? 0 : 1;
}
