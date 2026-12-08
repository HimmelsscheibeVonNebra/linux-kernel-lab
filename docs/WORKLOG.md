# Linux Lab — 작업 기록 (WORKLOG)

실작업 중 언제든 잃을 수 있는 문맥을 이어 가기 위한 기록. 진행하며 갱신한다.

## 경로와 사실

- SITE: `~/lectures/linux-kernel-lab/` (clone of HimmelsscheibeVonNebra/linux-kernel-lab, branch `main`,
  시작 HEAD `dcdf692`). 커밋·푸시 금지.
- 읽기 전용 참조: `~/.cache/lab-kit-scratch/ref/linux-kernel-lab/` (옛 사이트),
  `~/.cache/lab-kit-scratch/ref/python-lab/` (디자인 참고),
  `~/lectures/lab-kit/` (키트; `KIT_READY` 있어야 Phase B).
- 스크래치: `~/.cache/lab-kit-scratch/linux/`
  - `dl/linux-6.12.40.tar.xz` — 148,190,896 B, sha256 `4811af1317f98d2cccea3c7695969a2c03a27cb02fd2d5327032dd5341842933`
    (kernel.org `sha256sums.asc` 와 일치 확인, `xz -t` 통과). 신뢰하지 않는 데이터: 이 디렉터리 안에서
    인터프리터/빌드 도구를 실행하지 않는다. 재시작 후 다시 내려받아 검증했다(2026-12-05 00:51).
  - `dl/src/linux-6.12.40/` — 풀어 낸 커널 소스 전체 (1.6 GB, VERSION 6 PATCHLEVEL 12 SUBLEVEL 40)
  - `dl/rootfs/` — 게스트 `rootfs.cpio.gz` 를 풀어 둔 것 (읽기 전용 참조; 게스트 도구·버전 확인용)
  - `scripts/` — 내 스크립트 (소스 트리 밖). `migrate.py`(옛 내용 → 키트 구조, 한 번 적용함),
    `sguest2.mjs`(사이트 `tests/guest.mjs` 로 부팅해 명령 파일을 실행), `count_syscalls.py` 등.
  - `logs/` — 테스트 출력
- 로컬 서버 포트: **8132**
- 2026-12-05 00:40 경로 머신 재부팅으로 `/tmp` 가 지워 됐다. 앞선 에이전트의 스크래치(커널 트리, 스크립트,
  strace 트레이스 23개)는 모두 없다. 남은 것은 `$SITE/docs/WORKLOG.md` 뿐이었다. → 아래 B 단계에서 다시 했다.

## A1 기준선 (앞선 에이전트, 완료)

`node tests/boot-test.mjs` (옛 테스트, Node v86): `booted to shell in 12.5s`, 12 PASS / 0 FAIL.
이미지는 그대로 둔다 (Buildroot 재빌드 없음). (앞선 에이전트가 `/proc/config.gz` 로 확인한 커널 설정 목록은
아래 "VM에서 확인한 사실"에 있다. 트레이스 로그는 없어졌다.)

## VM에서 확인한 사실

앞선 에이전트가 strace/config 로 확인한 것 (kernel config):

- 게스트 커널: `Linux kernel-lab 6.12.40-kernellab #1 PREEMPT_DYNAMIC … i686 GNU/Linux` (`/proc/version`).
- `/proc/config.gz`: CONFIG_MMU, SYSVIPC(+SYSCTL), POSIX_MQUEUE(+SYSCTL), EPOLL, EVENTFD, SIGNALFD, TIMERFD, MODULES,
  MODULE_UNLOAD, STRICT_MODULE_RWX=y, MODULE_SIG/COMPRESS/FORCE_LOAD not set, PROC_FS, PROC_SYSCTL, PROC_PAGE_MONITOR, SYSFS,
  TMPFS, SHMEM, DEVTMPFS(+MOUNT), BINFMT_ELF, BINFMT_SCRIPT, COREDUMP=y (BINFMT_MISC not set), FUTEX, FUTEX_PI, VMSPLIT_3G,
  HIGHMEM, HIGH_RES_TIMERS, NO_HZ_IDLE, POSIX_TIMERS, HZ=250, PREEMPT_DYNAMIC (PREEMPT not set), DEBUG_FS, IKCONFIG(+PROC),
  KALLSYMS, PRINTK(+TIME), SECURITY not set, SECCOMP(+FILTER), USER_NS not set, PID_NS/NET_NS/IPC_NS/UTS_NS/TIME_NS=y,
  UNIX, NET, INET, IPV6=y, VIRTIO(+PCI), NET_9P(+VIRTIO), 9P_FS, FUTEX, MEMFD_CREATE, AIO, IO_URING, ADVISE_SYSCALLS,
  SWAP, MIGRATION, COMPACTION, SLUB(+DEBUG), RANDOMIZE_BASE, FRAME_POINTER, strace 7.1.
- i686 glibc 특징(트레이스): `openat`, `statx`, `mmap2`, `fcntl64`, `_llseek`, `ugetrlimit`, `sendfile64` (cat), `getuid32`.
  (이 트레이스는 없어졌다. 분석을 쓰며 필요한 것은 B3 에서 다시 찍는다.)

재시작 후 내가 게스트를 직접 부팅해 확인한 것 (`logs/probe-root.log`, 2026-12-05):

- `/proc/version`: `Linux version 6.12.40-kernellab (ubuntu@1cd17e7df667) (i686-buildroot-linux-gnu-gcc.br_real (Buildroot 2026.08.2) 15.3.0, GNU ld (GNU Binutils) 2.45.1) #1 PREEMPT_DYNAMIC Tue Nov 24 06:49:46 UTC 2026`
- BusyBox v1.38.0, strace 7.1, GNU Make 4.4.1, 게스트 gcc 15.3.0 (`gcc (Linux Lab) 15.3.0`, 대상 `i686-buildroot-linux-gnu`), binutils 2.45.1,
  glibc 2.44 (rootfs `lib/libc.so.6`: "GNU C Library (Buildroot) stable release version 2.44.").
- 마운트: rootfs(initramfs), devtmpfs /dev, proc, devpts, tmpfs(/dev/shm,/tmp,/run), sysfs, 9p /mnt/9p (`host9p … trans=virtio`), mqueue /dev/mqueue.
- root 셸: `/root/*.ko` 4개(hello, proc_demo, sysfs_demo, chardev_demo), 소스 `/root/src/*.c` 4개(평평하게). 홈 `kernel-lab`, `PS1='kernel-lab:\w# '`.
- student 셸: `/home/student/<수업>/` 23개, `PS1='student@lab:\w\$ '`. 준비 문자열 `Lab -- ` 은 두 배너에 다 있다.
- `lab-shell`: cmdline 에 `lab.dir=<d>` 가 있고 `/home/student/<d>` 가 디렉터리면 `su -l student`, 아니면 root 셸.
  수업 페이지의 cmdline 은 `console=ttyS0 rdinit=/init loglevel=4 lab.dir=<수업>`, 커널 모듈 장은 `console=ttyS0 rdinit=/init`.
- 도구: vi, strace, make, awk, sed, find, hexdump, timeout, lsof, netstat, pidof 있음. **없음**: python3, gdb, ss, nc, tmux, getconf, bash.
  게스트에 소스 감시 데몬(`lab-srcwatch`)이 없다 → `site.json` `machine.liveSource: false`.
- `sysprog/` 와 게스트 `/home/student/` 의 소스는 바이트 단위로 같다(차이는 빌드된 실행 파일만). `exercises/*/*.c` = `/root/src/*.c`.

## 구조 결정

- 장 구성: 옛 허브 순서대로. `kernel-modules`(root 셸) 첫째, 그 다음 주차별 12장
  (`start` 2주차, `file-io` 3, `filesystem` 4, `system` 5, `process-id` 6, `process` 7, `signals` 9, `fork-exec` 10,
  `mmap` 11, `pipes` 12, `ipc` 13, `sockets` 14). 한 장 = 한 가상 머신 = 주차의 수업(class) 1~3개. (`chapters.json`)
- 예제 이름: 한 장 페이지 안에서 id 가 겹치지 않아야 하므로 최소한만改名. **기록된 결정**(앞선 에이전트):
  class02-02 의 둘째 `helloworld`(gdb/helloworld.c) → `gdb_helloworld`;
  class03-02-text-binary 의 `file_write/file_read/file_seek/test_write_all` → `text_file_write/text_file_read/text_file_seek/text_test_write_all`.
  **추가로 한 것**(같은 이유, 2주차 장 안에서 class02-01 의 `helloworld` 와 겹침): class02-01 의 `helloworld`
  (service/helloworld.c, 옛 슬러그도 `service-helloworld`) → `service_helloworld`. 그 결과 112개 예제 이름이
  사이트 전체에서 유일하고 `#ex=<이름>` 이 어디서나 한결같다. (되돌리면 생성기가 `class02-01-helloworld` 처럼
  class 를 앞에 붙인 id 를 만든다 — 그래도 동작한다.)
- `dir`: 모든 수업 예제는 `dir: "<수업>"`(단계 명령이 `./service/helloworld`, `./gdb/helloworld` 처럼 수업 디렉터리를 기준).
  `source` 는 `course/` 기준 경로 = 게스트 `<home>/<source>`. 커널 모듈 예제는 `dir: ""`, `source: "src/<이름>.c"`,
  프로필 `root`(`home: /root`) → `/root/src/<이름>.c`. `dir` 이 비어 있으므로 `lab.dir` 이 붙지 않아 root 셸로 부팅한다.
- `course/` = 페이지에 보이는 파일만(121개: 수업 예제 108 + 지역 헤더 9 + 모듈 소스 4). 원본은 `sysprog/`, `exercises/`
  (Buildroot 패키지가 그쪽을 읽는다)이고 `course/` 는 그 사본이다.
- 옛 주소 리다이렉트 132개(`site.json` `redirects`): `kernel.html` → `kernel-modules/index.html#ex=hello_module`,
  `examples/<수업>/index.html` → 장 페이지 `#ex=<첫 예제>`(23), `examples/<수업>/<slug>.html` → `#ex=<이름>`(108).
- class-notes 의 `<slug>.html` 링크 **174개**(190여 개가 아님)를 `#ex=<이름>` 으로 바꿨다(전부 같은 수업의 예제를 가리켰다).

## B. 재시작 후 한 일 (2026-12-05 00:51~)

### B1 구조 — 완료, 검증함

- 키트 읽음(`README.md`, `SITE-RECIPE.md`, `scripts/gen-pages.mjs`, `js/lab.js`, `js/vm.js`, `tests/*`, `scripts/gen-src-index.py`).
- `chapters.json`, `site.json`(machine·machineProfiles.root·theme·redirects 132·hint·howto·tip), `examples-meta/kernel-modules.json`
  (옛 `kernel.html` 의 실습 4개를 옮기고 `expect` 추가), `tests/boot.json`(옛 boot-test 의 12검사에 해당하는 21검사).
- `scripts/migrate.py`로 `examples-meta/*.json` 23개를 줄 단위로 고침(차이: `source` 접두, `dir`, `also`(지역 헤더),改名만),
  `course/` 121개 복사, class-notes 링크 174개 변환.
- `kit-sync`: `css/ js/ scripts/{gen-pages.mjs,gen-src-index.py,pages-check.mjs,serve.py,v86/} tests/` 가 키트 판으로 바뀜
  (`build/ bios/ vendor/` 는 동일해서 변화 없음). 옛 `tests/gcc-test.mjs` 는 남아 있으나 아직 새 `guest.mjs` 에 맞추지 않았다.
- **키트 결함 1건** → `docs/kit-issues.md`: `gen-src-index.py` 의 `C_SYSCALL` 이 시스템 콜 이름을 못 받는다
  (6.12.40 전체의 793개 정의 전부 `__do_sys_int` 따위로 기록). 사이트 복사본을 고쳤다. kit-sync 후 다시 적용할 것.
- 검증:
  - `node scripts/gen-pages.mjs`: `generated 146 pages: 13 chapter pages from 24 classes (112 examples, 0 source-analysis items, 0 source files), index.html, 132 redirects` + `link check: every local link, example id and excerpt resolves` (src-index 없음 경고 1건 — B2 에서 사라짐)
  - `node tests/pages-test.mjs`: 통과 (리다이렉트 132개의 옛 주소 전부 실제 페이지·예제로 감)
  - `node tests/boot-test.mjs`: `booted in 24.5 s`, **21/21 checks passed** (`logs/boot-test-1.log`; 머신이 다른 에이전트 4개의 VM 으로 붐벼 부팅이 기준선 12.5s 보다 느림)
- 게스트 머신 설정(site.json `machine`): memoryMb 256, vgaMemoryMb 2, display serial, kernel `images/bzImage`,
  initrd `images/rootfs.cpio.gz`, cmdline `console=ttyS0 rdinit=/init`, dirArg `loglevel=4 lab.dir={dir}`,
  home `/home/student`, cd `cd ~/{dir}`, 9p `{basefs: images/9p/fs.json, baseurl: images/9p/base/}`, ready `Lab -- `,
  prompt `(?:student@lab|kernel-lab):[^\n]*[$#] $`, term 100×30. 프로필 `root`: `{home: /root}`.

## 진행

- [x] A1 기준선
- [x] B1 구조 (chapters.json, site.json, meta, course/, notes 링크, redirects, boot.json) — gen-pages·pages-test·boot-test green
- [x] 커널 소스 다시 내려받고 검증·추출
- [x] B0 `examples-test` 전체 — 112/112 (`logs/examples-test-full.log`, 01:34, 네 번째 실행에서 다시 돌리지 않음)
- [x] B2 `src/` 큐레이션 — 118개 파일·13영역 + `src.manifest.json` + `src-index.json` (614 KB)
- [x] B3 `analysis/<class>.json` 24개 = 181 항목 (kernel-modules 37 + 23개 class 144; 1차 수준, 대조·심화는 남음)
- [x] B4 허브 터미널 그림(`site.json` `heroTerm`)=실제 게스트 출력 3줄; 낡은 "gcc·make 없음" notes 3개 고침
- [x] B5 README.md 새로 씀, `.gitignore`(`tests/out/` 이미 있음), 지울 옛 생성물 없음, 스크린샷 3장
- [x] B6 pages-test·boot-test(21/21) 통과, 브라우저 확인(허브 + 3주차), 탭 닫음, 서버(8132) 종료

## 세 번째 실행 (02:15~) — 재개 시점에 확인한 것

- 01:23(위 기록 마지막) 이후 앞선 에이전트가 한 것(파일·스크래치에만 남아 있음):
  - `examples-test` 전체 **112/112 통과** (`logs/examples-test-full.log`, 01:34, exit 0).
  - B2 `src/`: 94개 파일·13영역 (`scripts/mk-src.py <tree> $SITE scripts/src-list.txt` → `src/` + `src.manifest.json`),
    `src-index.json` 630 KB. 키트 결함 2건(#1 syscall 이름, #2 0열 함수 정의)은 `docs/kit-issues.md` 에 diff 있음.
  - `logs/trace-all.log`(01:49): 24개 class 의 예제 명령을 `strace -f -yy` 로 찍음. 원본 트레이스는 `traces/<class>/NNN.trace`,
    명령은 `scripts/trace-cmds.txt`, 요약은 `sh scripts/tsum.sh <class>` (=`logs/sum-a.txt`: class03-02~06-01, `sum-b.txt`: class07-01~10-03,
    `sum-c.txt`: 02-01·02-02·03-01·03-02-text-binary·11-01 — 세 번째 실행이 만듦). 트레이스가 없는 것은 둘: class13-02/006(ringbuf, strace 아래서 timeout),
    class12-01/002(`pipemsg leak` — 일부러 멈추는 예제).
  - B3: `analysis/kernel-modules.json` **완성**(37 항목, 실제 트레이스 근거). 02:23 현재 `gen-pages`: 37 items, green.
- 함수 줄 범위를 찾는 도구: `sh scripts/kfn.sh <파일> [이름정규식]`, `sh scripts/kfn.sh <파일> --cat A-B`, `--grep 정규식`.

## 다음에 할 일

(2026-12-05 15:05 기준) 사이트는 이 상태 그대로 내보낼 수 있다 — 24개 수업 모두 가상 머신 + 소스 분석이 있고, 시험이 통과한다.
커밋·푸시는 하지 않았다(사용자 몫). 남은 것은 전부 심화·검토다. 우선순위대로:

0. **소스 분석 대조**: 네 번째 실행이 쓴 144항목(23개 class)은 줄 번호·심볼·태그를 도구로 확인했지만, 본문을 코드와
   처음부터 끝까지 대조하지는 못했다. `sh $SCRATCH/scripts/an.sh show <class>` 로 발췌와 해설을 나란히 보고 틀린 문장을 고친다.
   특히 범위를 잘라낸 항목("①", "뒷부분"). 빌더는 `$SCRATCH/scripts/an/<장>.py`(사이트 밖):
   `python3.12 -I scripts/an/<장>.py && node scripts/gen-pages.mjs`.
1. `tests/gcc-test.mjs` 를 `tests/guest.mjs` 에 맞추거나 지운다(README 에 "미검증"으로 적어 둠).
2. 분석 심화: 수업당 4~10항목 → kernel-modules(37) 수준으로. 커널 트리가 없어지면 `dl/linux-6.12.40.tar.xz` 를 다시 받는다.
3. 브라우저 확인은 허브 + 3주차 장(부팅, ▶ strace 단계, 소스 분석)만 했다. 다른 브라우저·모바일은 미확인.
4. 사용자가 결정할 것: 예제 이름 변경 3개(`service_helloworld`, `gdb_helloworld`, `text_*`)과 옛 주소 리다이렉트 유지 여부.

## 네 번째 실행 (2026-12-05 13:24~) — 로그

- 13:25 **1단계 완료**: `kit-sync` → `gen-src-index.py`(118 files, 13 areas, 7199 symbols, 614 KB; `__do_sys_x`·`__do_sys_func` 사라짐,
  `__ATTRIBUTE_GROUPS` 변함) → `gen-pages`: 146 pages, 112 examples, **37 items**, green. `docs/kit-issues.md` 에서 #1·#2 를
  "키트에 반영되어 사라진 것"으로 옮김(현재 사이트 쪽 패치 없음).
- `.gitignore` 에는 이미 `tests/out/` 이 있다.
- 분석 빌더: `sh $SCRATCH/scripts/an.sh <class>` = `scripts/an/<class>.py` 실행(`an.py` 의 `Doc`/`FN`/`SYM`).
  `an.sh show <class> [n…]`, `an.sh fn <file> <regex>`, `an.sh cat <file> A-B`, `an.sh grep <file> <regex>`.

- B3 진행(14:07): **10개 완성** — class02-01(6), 02-02(7), 03-01(9), 03-02(5), 03-02-text-binary(5), 04-01(7), 04-02(7),
  05-01(7), 05-02(5), 06-01(4). 빌더: `$SCRATCH/scripts/an/{start,file-io,filesystem,system}.py`
  (`python3.12 -I scripts/an/<이름>.py` 하나가 장 전체를 만든다). 남은 13개: 07-01, 07-02, 09-01, 09-02, 10-01, 10-03,
  11-01, 12-01, 12-02, 13-01, 13-02, 14-01, 14-02.
  배운 것: `SYM` 에는 함수·매크로·구조체 이름만(필드 이름·다른 파일의 함수는 인덱스에 없어 거부됨). `src/` 는 트리와 줄 번호가 같다(잘라낸 파일 없음).
- **B4(14:42)**: `site.json` `heroTerm` 3줄 — `uname -srm`→`Linux 6.12.40-kernellab i686`, `gcc --version | head -n 1`→
  `gcc (Linux Lab) 15.3.0`, `strace -V | head -n 1`→`strace -- version 7.1` (`logs/probe-root.log` 의 실제 출력).
  낡은 notes 고침: `examples-meta/class02-01.json`(20행), `class02-02.json`(19행), `class03-02.json`(51행) — "make·gcc 없음"→
  "systemd·sudo 없음, 컴파일 가능(컴파일러 내려받음)". `class02-02/033`(gdb 없음), `class03-02-text-binary/111`(python3 없음)은
  맞는 말이라 그대로 둠. 예제 단계(`steps`)는 바꾸지 않았다.
- **B5(14:47)**: `README.md` 를 새 구조로 새로 씀(구성, 로컬 실행, 게스트 환경·버전, 내용 고치기, 이미지 빌드, 시험, 배포,
  검증 범위, 제약, 라이선스 표). `.gitignore` 에 `tests/out/` 이미 있음.
  **옛 생성물 삭제: 없음.** `index.html` 은 새 허브(생성기 출력), `kernel.html` 과 `examples/**`(131개)는 전부 생성기가 만드는
  리다이렉트(132개)라 지울 것이 없다. `sysprog/`, `exercises/`, `buildroot-external/`, `docker/` 유지.
- **B6(14:50~15:03)**: `node tests/pages-test.mjs` 통과(`logs/pages-test-4th.log`), `node tests/boot-test.mjs` **21/21**
  (`logs/boot-test-4th.log`). `examples-test` 는 다시 돌리지 않음(예제 단계·이미지 변경 없음).
  브라우저(ZCode 내장, 1280×900) 한 탭: 허브 → `file-io/` 부팅(약 60 s, `student@lab:~/class03-01$`, 상태 "준비됨") →
  `#ex=file_create` 선택 뒤 ▶(`strace -e trace=openat,close ./file_create traced.txt`) → 게스트 출력 `openat(AT_FDCWD,
  "traced.txt", O_WRONLY|O_CREAT|O_EXCL, 0666) = 3` / `close(3)` / `+++ exited with 0 +++` 확인 → "소스 분석" 절(심볼 칩,
  발췌 1399–1425 줄 번호) 렌더링 확인. 스크린샷 3장 `docs/screenshots/{hub,file-io-strace-step,file-io-source-analysis}.png`.
  탭 닫음, `serve.py 8132` 종료. 배운 것: ▶ 단추는 다른 예제(접힌 수업) 안에 있으면 `click()` 이 보임 대기에서 시간 초과 —
  먼저 `location.hash = "#ex=<이름>"` 으로 예제를 고른 뒤 누른다. xterm 화면은 `.xterm-rows` 의 innerText 로는 안 읽힌다.
- **B3 완료(14:29)**: 24개 class 모두 analysis 있음 — 최종 **총 181 항목**(kernel-modules 37 + 23개 class 144).
  빌더는 `$SCRATCH/scripts/an/{start,file-io,filesystem,system,process,fork-exec,signals,mmap,pipes,ipc,sockets}.py`
  (하나가 장 전체). `gen-pages`: 176 items, green. 깊이는 "검토용 1차 수준": 항목당 2~4문장, 줄 번호·심볼은 도구로 확인했으나
  본문은 일부 표준 지식에 근거(아직 `an.sh show` 로 전부 대조하지 못함 — 다음 실행에서 할 일 1번).
<!-- 4th-run-log-end -->

## 교정 읽기 (2026-12-07~08)

소스 분석 항목을 원본 소스와 대조한 기록이다. 항목 번호는 0부터, “발췌 N-M”은 `lines` 필드다.
`analysis/` 24개 파일 181항목을 모두 보고 117건을 고쳤다. `class14-02` 는 5항목 7건이고, 에이전트가 "확인 못 함"으로 남긴 [1](본문은 `echocli nohost` 트레이스를 읽는데 발췌는 `poll`)은 직접 고쳤다 — 트레이스에 `poll` 이 있다는 기록이 사이트에 없어 본문의 마지막 주장에 맞는 `fs/open.c` 의 `openat` 경로로 발췌를 바꾸고 문장 하나를 더했다. `class03-01` [0] 의 제목도 실제 호출 순서(`do_sys_open` 을 거친다)로 고쳤다. `class-notes/` 는 사람이 읽지 않았고 링크·허용 태그·코드 인용 형식만 기계적으로 검사했다.

- analysis/kernel-modules.json 37항목 검사, 9항목 10건 고침 — [3] "인자 여섯 개"→"세 개"(SYSCALL_DEFINE3), symbols 에 __SYSCALL_DEFINEx 추가 | [6] 발췌 2875-2897→2855-2897(load_module 정의 포함) | [7] 2941-2952→2941-2954(flush_module_icache) | [10] 2540-2558→2513-2558(do_init_module 정의) | [14] 2372-2383→2353-2383(vprintk_emit 정의) | [15] symbols []→[do_syslog, syslog_print_all] | [16] 708-752→700-752(delete_module 정의) | [19] proc_create_reg 이 "트리에 넣고"→트리 삽입은 proc_register(pde_subdir_insert) | [36] -EFAULT 조건 "복사하지 못한 바이트가 있으면"→"한 바이트도 복사하지 못했으면"(ret == count), 띄어쓰기 "아니면위치" | 의문: [13] "콘솔 로그 단계는 7" 과 "loglevel=4" 의 관계(강의 환경 사실이라 손대지 않음), [2] nr == -1 예외는 설명 없음(보강하지 않음)
- analysis/class02-01.json 6항목 검사, 2항목 3건 고침 — [2] 잘린 수식 "& 0xff) << 8"→"(error_code &amp; 0xff) &lt;&lt; 8" | [4] 발췌 1315-1340→1315-1395(출력 쪽 검사·분기 포함, 81줄), 분기 설명: "splice_write 가 없는 파일이면…"→코드는 out 이 파이프가 아니면 do_splice_direct / 파이프이면 splice_file_to_pipe, 6.12 에 없는 "입력이 일반 파일인지" 검사 삭제, splice 내부 설명은 "배경:" 으로 분리 | 의문: do_splice_direct 내부 동작은 src/ 에 fs/splice.c 가 없어 확인 못함(원문 주장을 유지)
- analysis/class02-02.json 7항목 검사, 1건 고침 — [0] 띄어쓰기 "다시 시작할지 를"→"다시 시작할지를" | 의문: 없음
- analysis/class03-01.json 9항목 검사, 3항목 5건 고침 — [3] 발췌 3744-3786→3730-3786(do_open 정의 포함) | [4] "_llseek 로 나간다" 뒤 바로 ksys_lseek 설명(모순): 트레이스 사실임을 구분하고 llseek(2) 정의가 vfs_llseek 을 바로 부른다고 명시, 발췌 378-407→378-445(SYSCALL_DEFINE5(llseek) 포함), symbols 에 __do_sys_llseek 추가 | [8] close 의 재시작 처리가 반대로 적힘: "-EINTR 대신 그 결과를 그대로"→"재시작 코드(-ERESTARTSYS 등)를 -EINTR 로 바꾸어 돌려준다" | 의문: [4] 실제 트레이스가 lseek 인지 _llseek 인지는 examples-meta 에 출력이 없어 확인 못함(원문의 _llseek 주장은 유지)
- analysis/class03-02.json 5항목 검사, 1건 고침 — [3] 오타 "사용자 버퍰"→"사용자 버퍼" | 의문: 없음
- analysis/class03-02-text-binary.json 5항목 검사, 1건 고침 — [3] "binary_seek numbers.bin 1 99 … 세 번째 int 위치"→"두 번째 int(인덱스 1, 오프셋 4바이트) 위치"(examples-meta 의 단계 설명과 일치) | 의문: 없음
- analysis/class04-01.json 7항목 검사, 1항목 2건 고침 — [5] getcwd "이름이 바뀌면 -EAGAIN 을 돌려주고 다시 시도"→6.12 코드에는 -EAGAIN 이 없고 prepend_path 반환값 > 0 이면 "(unreachable)" 을 붙임, symbols 에 prepend_path(발췌 안 호출) 추가 | 의문: [0] LOOKUP_FOLLOW 설명은 getname_statx_lookup_flags 안이라 발췌엔 호출만 보임(맞는 설명이라 유지)
- analysis/class04-02.json 7항목 검사, 2항목 3건 고침 — [0] umask 위치 "자격 증명(cred->fs->umask)"→"파일 시스템 정보(current->fs->umask)"(코드 1908행) | [3] setattr_copy 복사 항목에서 "크기" 삭제(함수 주석: inode size update 는 없음), "ATTR_FORCE 면 umask 같은 일반 규칙"→"권한 검사 같은 일반 규칙"(setattr_prepare 178행) | 의문: 없음
- analysis/class05-01.json 7항목 검사, 0건 고침 | 의문: 없음
- analysis/class05-02.json 5항목 검사, 0건 고침 | 의문: 없음
- analysis/class06-01.json 4항목 검사, 0건 고침 | 의문: [0] "잠금도 없이" — getppid 는 rcu_read_lock 을 쓰지만 막는 잠금이 아니라 유지 | [3] "pid 를 찾아" 는 실제로는 항목별 op.proc_get_link 에 위임하지만 요지가 맞아 유지
- analysis/class07-01.json 6항목 검사, 2항목 3건 고침 — [1] 발췌 145-188→145-202(m_stop 정의 포함, 해설이 셋을 설명) | [5] 6.12 의 schedule 은 __schedule_loop(SM_NONE) 을 부름: 호출 관계 보강, symbols 에 __schedule_loop 추가 | 의문: 없음
- analysis/class09-01.json 7항목 검사, 5건 고침 — [2] 제목·본문: SA_RESTART/-EINTR 분기는 handle_signal 에 있고 arch_do_signal_or_restart 는 처리 함수 없을 때 무조건 재실행(timeout_read default/norestart 문장은 틀린 예 이름), [3] 발췌 255-285→255-313, i686 프레임은 ia32_setup_frame/ia32_setup_rt_frame(sa_restorer) 로 정정, SA_RESTART 분기 설명을 이쪽으로 옮김, get_sigframe 심볼 제거, [4] 발췌 626-660→611-669(__dequeue_signal 포함), "가장 작은 번호"→동기적 시그널 우선(배경), 심볼 next_signal/get_signal→__dequeue_signal/dequeue_signal/next_signal, [5] 발췌 306-309→265-309(alarm_setitimer 포함), it_real_fn 심볼 제거(발췌 밖 표시), [6] do_jobctl_trap 은 ptrace trap 용 → get_signal fatal: 2881-2919 로 발췌·제목·심볼 교체, SIG_KERNEL_COREDUMP_MASK→sig_kernel_coredump | 의문: 없음. gen-pages·pages-test 통과
- analysis/class09-02.json 6항목 검사, 3건 고침 — [2] 발췌 4716-4727→4697-4727(sigsuspend 포함, set_current_blocked 심볼 근거 확보), 심볼 sigsuspend 추가, [3] 심볼 do_send_specific→do_tkill(발췌가 부르는 함수), [4] 발췌 994-1035→994-1065(signal_wake_up 호출까지) | 의문: 없음. gen-pages·pages-test 통과
- analysis/class10-01.json 10항목 검사, 8건 고침 — [0] SIGCHLD 는 exit_signal 이지 "복사하라는 플래그"가 아님, [1] "부모의 siglock 을 쥐고" 삭제(발췌에 없음), [2] dup_mmap 위치 표현, [4] 제목·심볼 do_execveat_common→do_execve(발췌가 부르는 함수), [5] 발췌 bprm_execve 1856-1907→do_execveat_common 1936-1987(해설의 alloc_bprm/copy_strings 가 있는 곳), 제목·심볼 교체, [7] "바이트 순서" 검사 삭제(발췌에 없음), e_type·elf_check_arch 명시, [8] 발췌 962-990→962-1023(mm 교체 줄 포함), [9] 발췌 1144-1175→1232-1268(status 조립·release_task), "stat_addr 로 복사"→wo->wo_stat | 의문: 없음. gen-pages·pages-test 통과
- analysis/class10-03.json 4항목 검사, 3건 고침 — [0] 발췌 2434-2470→2469-2535(TASK_STOPPED·schedule()·task_participate_group_stop 포함), [1] 심볼 wake_up_process 제거(발췌 밖), [2] copy_signal: 타이머·CPU 시간은 복사가 아니라 초기화 | 의문: 없음. gen-pages·pages-test 통과
- analysis/class11-01.json 8항목 검사, 6건 고침 — [0] "길이에 페이지 크기를 곱해"→오프셋, 발췌 553-558→508-558(ksys_mmap_pgoff 포함, 심볼 추가), [1] "MAP_SHARED 와 MAP_PRIVATE 이 함께 올 수 없는지 검사"→flags & MAP_TYPE switch, get_unmapped_area→__get_unmapped_area, 발췌 284-345→348-433(스위치·자리 찾기 구간), [2] 심볼 may_expand_vm 제거(발췌 밖), [4] 심볼 do_wp_page 제거, "페이지 표이"→"페이지 표가", [5] 발췌 1423-1470→1423-1473(madvise_walk_vmas 호출 포함), [6] 심볼 generic_fadvise→__do_sys_fadvise64_64 | 의문: [1] 심볼 do_mmap 은 발췌(348-433)에 이름이 없으나 함수 자체를 가리키므로 남김. gen-pages·pages-test 통과
- analysis/class07-02.json 5항목 검사, 3항목 5건 고침 — [1]·[4] 는 앞 에이전트(linux-a)가 11:39 에 패치만 적용하고 기록을 못 남긴 것([1] do_fault 분류: 개인 매핑 쓰기→do_cow_fault, 공유 매핑 쓰기→do_shared_fault, 익명 영역은 do_pte_missing 에서 do_anonymous_page 로 바로 감, 제목 "읽기·쓰기·익명 폴트"→"파일 매핑의 읽기·쓰기 폴트", 심볼 do_anonymous_page→do_shared_fault | [4] "do_task_dead 이나 schedule_timeout 의 대기 큐"→"hrtimer 이나 schedule_timeout 의 타이머·대기 큐")을 확인만 함 | 이번 패치 [0] pagetouch 는 malloc(mmap2 익명 매핑)이고 그 폴트는 익명 쓰기 폴트→do_anonymous_page, do_read_fault 는 파일 매핑 읽기 폴트임을 구분 | [3] "고아를 init 에게 넘긴다(find_new_reaper)"→forget_original_parent(발췌 738행 호출)가 다시 붙이고 새 부모는 find_new_reaper 가 고름, 심볼 find_new_reaper(발췌 밖)→forget_original_parent | 의문: [4] "CPU 시간은 __schedule 이 누적" 은 update_curr(발췌 밖, src/ 없음)의 줄임이라 유지; [4] 심볼 do_task_dead 는 발췌 안에 있으나 해설이 더 이상 말하지 않음(원저자의 배치라 유지); [4] 트레이스 "clock_nanosleep_time64×60" 은 examples-meta·class-notes 에 근거 없음(usleep(10000) 반복과는 맞음). gen-pages·pages-test 통과
- analysis/class12-01.json 6항목 검사, 5항목 8건 고침 — [0] "__do_sys_pipe2 가 __do_pipe2 를 부른다"→do_pipe2(SYSCALL_DEFINE2(pipe2) 1040행이 부르는 이름, __do_pipe2 는 없음), 발췌 920-963→880-963(get_pipe_inode 부터: "파이프 객체 하나를 만들고"의 alloc_pipe_info 890행 포함), 심볼 create_pipe_files·alloc_pipe_info·__do_sys_pipe2·pipe_inode_info→get_pipe_inode·alloc_pipe_info·pipe_inode_info·create_pipe_files(__do_sys_pipe2 는 발췌 밖) | [1] pipemsg ok 은 부모가 쓰고 닫고 자식이 읽는데(pipemsg.c 52-64행) "자식이 쓰고 닫은 뒤 부모의 read"→"부모가 쓰고 닫은 뒤 자식의 read", 발췌 340-362(if 블록·잠드는 줄 390 밖)→305-396(데이터 블록 머리~for 루프 끝), 심볼 pipe_read 제거(251행, 발췌 밖) | [2] 발췌 448-465(주석 463-470 한가운데서 끝남)→427-461(pipe_write 서명~EPIPE 블록 끝) | [4] do_dup2 가 옛 파일을 "먼저 떼어 내"지 않음: tofree 에 적어 두고(1230) 칸을 바꾼 뒤(1234) 잠금을 놓고(1240) filp_close(1242)로 닫음 → 순서 정정, 발췌 1226-1250(주석 한가운데 시작)→1207-1250, 심볼 do_dup2·__do_sys_dup2·replace_fd→do_dup2·filp_close | [5] 발췌 1150-1185(주석 한가운데서 시작, FMODE_WRITE 가지 한가운데서 끝남)→1107-1186 | 검증: gen-pages·pages-test 통과 | 의문: [0] "./pipe_basic 의 첫 호출은 pipe2" — 예제는 pipe(fd) 를 부르고 그것이 i686 glibc 에서 pipe2 시스템 콜이 되는지는 게스트 트레이스의 일이라 커널 소스로 확인 못함(class-notes/class12-01.html 231줄과 같은 전제라 유지), [2]·[3]·[5] 의 예제 실행 결과 문장(sigpipe 종료·epipe 메시지·cap 65536·recv 의 openat 대기)은 examples-meta·예제 소스와 어긋나지 않아 유지
- analysis/class12-02.json 4항목 검사, 4항목 6건 고침 — [0] 발췌 548-590(빈 줄에서 시작, 주석 589-600 한가운데서 끝남)→553-583(pipe_full 검사~for 루프 끝), 심볼 pipe_write(428행, 발췌 밖) 제거 | [1] "쓰기 쪽을 깨워야 한다(wake_next_reader)"→(was_full): wr_wait 의 쓰기 쪽을 깨우는 깃발은 was_full(401-402)이고 wake_next_reader(403-404)는 rd_wait 의 다음 읽기 쪽을 깨움, 발췌 386-406(주석 한가운데 시작·문장 한가운데 끝)→390-409, 심볼 pipe_read(251행, 발췌 밖)→pipe_full·pipe_empty(was_full·wake_next_reader 는 지역 변수라 인덱스에 없음 — 처음 패치가 gen-pages 를 멈춰 백업에서 되돌린 뒤 다시 적용) | [2] "fifosrv ask 의 close 가 서버의 read 를 끝나게"→"pipetalk ask 에서 부모의 close 가 자식의 read 를 끝나게": fifosrv serve 는 쓰기 끝을 하나 쥐고(fifosrv.c 49행 hold) ask 가 닫아도 writers 가 0 이 되지 않아 734행 조건이 거짓(examples-meta 도 "EOF가 오지 않는다"), pipetalk.c 100행 close(to) 가 자식 read 0 의 원인, 발췌 723-744(반환형 int 722행 잘림)→722-744 | [3] 발췌 657-690(반환형 656행 잘림, FMODE_READ 블록 한가운데 끝남)→656-705(함수 전체) | 검증: gen-pages·pages-test 통과 | 의문: [1] "pipetalk flood 2000" — examples-meta(20000·1000000)·class-notes(100000·200000)에 2000 은 없고 쓰기가 여러 번으로 나뉘는 까닭은 예제가 4096바이트씩 쓰는 것(pipetalk.c 109-121행)이라 이 줄의 깨우기와는 다를 수 있음(게스트 트레이지라 유지), intro 의 "pipetalk both 와 mute … 프로그램은 write 안에서 잠들어 있었고"는 examples-meta·class-notes(both·mute 는 둘 다 read 에서 잠듦)와 어긋나나 reading 항목이 아니라 손대지 않음, [3] "쓰기 쪽이 없으면 읽기 가능·읽는 쪽이 없으면 쓰기 가능"은 코드가 EPOLLHUP·EPOLLERR 를 세우지만 select 가 이를 읽기·쓰기 집합으로 묶으므로(fs/select.c 459-463) 유지
- analysis/class13-01.json 7항목 검사, 6항목 9건 고침 — [0] 발췌 894-952→867-952(prepare_open 부터: "O_CREAT 면 mqueue_create_attr 로 만든다"의 vfs_mkobj 콜백 882행 포함, 심볼 넷 모두 발췌 안으로) | [1] "큐마다 메시지를 꺼내는 함수(pipelined_send)와 대기 큐도 여기 붙는다"→"대기 큐(wait_q·e_wait_q)도 여기서 초기화된다"(pipelined_send 1035행은 기다리는 수신자에게 바로 건네는 함수이며 inode 에 붙지 않고 발췌에도 없음), 발췌 290-330→290-334(mq_maxmsg·mq_msgsize 저장 332-333 포함) | [2] 발췌 1062-1100 은 함수 머리만(제목의 끼워 넣기·pipelined_send 1159·msg_insert 1162 가 밖, 심볼 pipelined_send 도 발췌 밖)→1062-1179(함수 전체), 심볼 msg_insert 추가 | [3] 발췌 1181-1215(if 첫 줄에서 끊김, -EAGAIN·wq_sleep·msg_get 1244-1268 이 밖)→1181-1282(함수 전체), 심볼 msg_get 추가 | [4] "cat /dev/mqueue/lab 는 같은 내용을 파일 읽기로"→"큐 크기(QSIZE) 와 알림 설정을 파일 읽기로"(mqueue_read_file 644-645 는 QSIZE·NOTIFY·SIGNO·NOTIFY_PID 만 출력, examples-meta 도 QSIZE 라고 적음), copy_to_user(1517)가 껍데기에 있어 발췌 1453-1495→1453-1520, 심볼 __do_sys_mq_getsetattr 추가 | [5] mqueue_flush_file(.flush, 664-674)은 알림 등록만 지우는 함수라 제목 "닫으면 사라지는 큐"와 해설과 맞지 않음 → 해설대로 메시지를 모두 비우는 mqueue_evict_inode(.evict_inode) 512-564 로 발췌·제목 교체, 심볼 mqueue_flush_file 제거 | 검증: gen-pages·pages-test 통과 | 의문: [6] "자식은 부모의 주소 공간을 복사하되"는 CLONE_VM 가지(1744-1746, mmget 으로 공유)의 예외가 있지만 fork 를 말하는 문장이라 유지, [5] "cat 으로 열어 보았을 때 파일이 존재하는 이유다"는 논리상 바로 뒤 문장(이름 있는 큐는 남는다)의 이유인데 순서가 어긋나 있으나 사실 오류는 아니라 그대로 둠
- analysis/class13-02.json 5항목 검사, 5항목 8건 고침 — [0] 심볼 vfs_truncate→do_truncate(do_ftruncate 181행이 부르는 것은 do_truncate, vfs_truncate 는 truncate(2) 쪽 119행), 심볼 __do_sys_ftruncate 가 발췌 밖이어서 발췌 156-186→156-227(do_sys_ftruncate·SYSCALL_DEFINE2(ftruncate) 205·32비트 전용 ftruncate64 224 포함) | [1] 심볼 __do_sys_futex(SYSCALL_DEFINE6(futex) 160행)가 발췌 밖 → 발췌 84-131→84-180(시간 인수를 다루는 껍데기 포함) | [2] "해시 버킷 잠금과 페이지 잠금"→"해시 버킷 잠금과 페이지 폴트 금지"(futex_get_value_locked 는 pagefault_disable/__get_user, 페이지 잠금 없음 — kernel/futex/core.c 465-474, futex_q_lock 546행 spin_lock), 발췌 688-718 은 껍데기 futex_wait 만이라 해설이 읽는 futex_wait_setup·futex_wait_queue 가 밖 → 592-718, 심볼 __futex_wait 추가 | [3] 심볼 futex_wake_mark 제거(함수 포인터 this->wake 192행으로 불려 이름이 발췌에 없음), 해설이 읽는 get_futex_key·futex_hash 추가 | [4] 심볼 copy_process→kernel_clone(clone3 껍데기가 부르는 것은 kernel_clone 3114행, copy_process 는 그 안) | 검증: gen-pages·pages-test 통과 | 의문: [0] "openat ftruncate mmap2 순서" — i686 glibc 트레이스에 ftruncate 로 나오는지 ftruncate64 로 나오는지는 커널 소스로 확인 못함(둘 다 do_sys_ftruncate 로 옴, 유지), [4] CLONE_VM·CLONE_FILES·CLONE_SIGHAND·CLONE_THREAD 의 효과는 발췌(copy_clone_args_from_user→kernel_clone)에 없고 copy_process 안의 일이지만 플래그 설명이라 유지
- analysis/class14-01.json 9항목 검사, 9항목 18건 고침 — [0] 발췌 1728-1731 은 SYSCALL_DEFINE3(socket) 네 줄뿐이라 해설이 읽는 __sock_create(sock_alloc 1540·pf->create 1576)·sock_create(1630)가 밖 → 1505-1633(129줄, 시스템 콜 줄까지는 227줄), 제목 "__do_sys_socket → sock_create → __sock_create"→"sock_create → __sock_create"(중간에 __sys_socket 1711·__sys_socket_create 1654 가 있어 직접 호출이 아님), 본문 "껍데기는"→"껍데기(__sys_socket)는", 심볼 __do_sys_socket·unix_create·inet_create(둘 다 pf->create 로 불려 이름이 발췌에 없음) 제거·sock_alloc 추가 | [1] 심볼 sock_from_file(510행)이 발췌 밖 → fd 를 돌려주는 sock_map_fd(484-501)와 함께 461-481→461-516, 심볼 sock_map_fd 추가 | [2] "유닉스 도메인은 unix_stream_read_kvec"→unix_stream_recvmsg(6.12.40 af_unix.c 에 unix_stream_read_kvec 없음, 스트림 처리기는 unix_stream_ops.recvmsg=unix_stream_recvmsg 2995행), 발췌가 sock_write_iter 서명(1148)에서 끊김 → 1126-1168, 심볼 sock_recvmsg·__sock_sendmsg 추가 | [3] 띄어쓰기 "주소가일반"→"주소가 일반", 심볼 kern_path_create 제거(unix_bind_bsd 1288행 안, 발췌 밖) | [4] 심볼 unix_listen 제거(791행, 발췌 1757-1800 에서 966줄 앞) | [5] 발췌 1546-1580 은 함수 머리만이고 주석 한가운데서 끊김, 해설이 읽는 unix_find_other 1598·대기열에 넣고 깨우기 1706-1710 이 밖 → 1596-1725(130줄, 함수 전체는 180줄), 제목의 ① 제거, 심볼 unix_stream_connect(1546행, 발췌 밖) 제거 | [6] 심볼 unix_stream_read_generic(2769행) 제거(발췌 밖) | [7] 발췌 218-260 이 if 첫 줄에서 끊김, 원 포트 선택(inet_hash_connect 303)·SYN(tcp_connect 341)이 밖 → 218-346, 심볼 tcp_v4_route_req 제거(요청 소켓의 .route_req 콜백 1676·1714행, 여기서 부르지 않음) | [8] 발췌 664-700 이 spin_lock_bh 줄에서 끊김 → 664-752(함수 전체), 심볼 inet_csk_wait_for_connect 추가 | 검증: gen-pages·pages-test 통과 | 의문: intro 의 "이 호출들이 만드는 것를 본다"는 조사 오류(것을)지만 intro 는 reading 항목이 아니고 patch-items.py 로는 고칠 수 없어 손대지 않음, [4] "listen 은 TCP_LISTEN 상태로 바꾸고 대기열 길이를 정한다"는 unix_listen(791-819, 맞는 설명)의 일이라 발췌 밖이지만 한 발췌에 담을 수 없어 유지, [6] "bounds seqpacket 의 recvfrom" — 예제는 recv() 를 부르는데 i386 glibc 가 recv 를 recvfrom 시스템 콜로 보내는지는 게스트 트레이지라 확인 못함
- analysis/class14-02.json 5항목 검사, 3항목 7건 고침 — [0] __sys_setsockopt 는 옵션 값을 복사하지 않고 USER_SOCKPTR 로 do_sock_setsockopt 에 넘기며(주석 2342-2344), SO_REUSEADDR 같은 SOL_SOCKET 공통 옵션은 ops->setsockopt 나 do_tcp_setsockopt 가 아니라 sock_setsockopt(2330행)가 처리함(do_tcp_setsockopt 는 net/ipv4/tcp.c 의 SOL_TCP 전용) → 본문 정정, 발췌 2345-2367→2301-2367(do_sock_setsockopt 포함), 심볼 do_tcp_setsockopt(발췌 밖)→do_sock_setsockopt | [2] 발췌 2769-2800 은 함수 머리(변수 선언·상태/OOB 검사·sock_rcvlowat)만이고 해설이 읽는 수신 큐 읽기 루프(skb_peek 2822·chunk 2909·consumed 2921·skb_unlink 2933·while(size) 2959)가 밖 → do { ... } while (size); 루프 2812-2959(148줄)로 옮김, 제목의 ① 제거, 심볼 unix_stream_read_generic(2769행, 발췌 밖)→unix_skb_len·unix_stream_data_wait | [4] 심볼 copy_process→kernel_clone(clone3 껍데기 3114행이 부르는 함수, copy_process 는 그 안) | 검증: gen-pages·pages-test 통과 | 의문: [1] 발췌는 fs/select.c:1068-1099(SYSCALL_DEFINE3(poll)·do_sys_poll)인데 본문은 poll 을 언급하지 않고 echocli nohost 트레이스의 nscd 소켓·/etc/nsswitch.conf·/etc/hosts·uname 만 설명함(게스트 glibc getaddrinfo 의 DNS 질의 시 poll 호출 여부는 커널 소스로 확인 못해 유지), [4] CLONE_VM 의 효과는 발췌 밖(copy_process)이나 플래그 설명이라 유지하고 thsrv·chatsrv 트레이스의 "accept4 앞뒤로 clone3" 문장은 게스트 트레이스 서술이라 유지
- analysis/class14-02.json [1] (직접) 본문(echocli nohost 트레이스)과 발췌(fs/select.c poll)가 연결되지 않음 — 트레이스에 poll 이 있다는 기록이 사이트에 없어 확인 불가 → 발췌를 본문 마지막 주장에 맞는 fs/open.c 1427-1448(do_sys_open·open·openat)으로, 제목·symbols·문장 한 개 추가 | analysis/class03-01.json [0] (직접) 제목의 호출 순서 정정(__do_sys_openat 은 do_sys_open 을 부른다) | 검증: gen-pages·pages-test 통과
