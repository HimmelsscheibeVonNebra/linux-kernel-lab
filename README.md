# Linux Lab

브라우저에서 32비트 x86 Linux 커널을 부팅하고, 강의 예제를 그 안에서 실행한 다음, **그 예제가 부르는 시스템 콜이
커널 소스에서 어떻게 처리되는지** 원본 줄 번호와 함께 읽는 강의 사이트입니다. 설치할 것이 없고 정적 파일만으로
동작하므로 GitHub Pages에 그대로 배포됩니다.

- **가상 머신** — [v86](https://github.com/copy/v86)(WASM x86 에뮬레이터) 위에서 [Buildroot](https://buildroot.org)로 만든
  Linux **6.12.40**(i686) 이 페이지 안에서 부팅합니다. 장 페이지 하나가 가상 머신 한 대입니다.
- **실행** — ▶ 버튼을 누르면 실행 순서의 명령이 게스트 셸에 입력됩니다. 직접 입력할 수 있고, `strace`, `vi`, `gcc`,
  `make`가 게스트에 들어 있습니다.
- **소스 분석** — 예제 아래에 그 수업이 실제로 부르는 시스템 콜의 커널 쪽 진입점(`__do_sys_*`), 주요 자료 구조와
  도우미 함수를 Linux 6.12.40 원본 코드 발췌(줄 번호 그대로)와 해설로 싣습니다. 뷰어에서 다른 파일·다른 심볼로
  교차 참조할 수 있습니다.

## 구성

```text
index.html, <장>/index.html          생성되는 페이지 (scripts/gen-pages.mjs 출력): 허브 + 장 13개
kernel.html, examples/…              옛 주소용 리다이렉트 132개 (같은 생성기 출력, site.json 의 redirects)
css/, js/                             스타일과 공용 스크립트 (v86 + xterm.js 연결, 소스 뷰어)
build/, bios/, vendor/xterm/          v86, SeaBIOS/VGA BIOS, xterm.js
images/                               bzImage, rootfs.cpio.gz, 9p 파일 목록과 데이터

site.json                             사이트 제목·소개, 가상 머신 설정, 리다이렉트
chapters.json                         장 → 수업(class) 구성
examples-meta/<수업>.json              수업별 예제 설명·실행 순서·기대 출력
class-notes/<수업>.html                수업별 강의 내용 (장 페이지에 삽입되는 HTML 조각)
course/                               페이지에 보여 주는 예제 소스 사본 (게스트의 /home/student 와 같은 내용)
analysis/<수업>.json                   소스 분석: 발췌 위치·심볼·해설
src/, src.manifest.json, src-index.json   Linux 6.12.40 중 이 사이트가 인용하는 118개 파일, 목록, 심볼 인덱스

sysprog/, exercises/                  강의 예제 소스와 커널 모듈 소스의 원본 (이미지 빌드가 읽는 쪽)
buildroot-external/, docker/           Buildroot 설정(커널 설정·rootfs·패키지), 이미지 빌드 환경
scripts/                              페이지 생성·소스 인덱스·로컬 서버·이미지 빌드 스크립트
tests/                                Node.js 헤드리스 시험과 시험 정의 (boot.json)
docs/                                 작업 기록(WORKLOG.md), 키트 결함 기록, 스크린샷
```

## 로컬에서 열기

```bash
python3 scripts/serve.py 8000        # http://127.0.0.1:8000/
```

`file://`로 직접 열면 WASM과 이미지를 불러오지 못하므로 반드시 HTTP 서버로 엽니다. `scripts/serve.py`는
HTTP Range와 `Cache-Control: no-store`를 지원합니다(`python3 -m http.server`로도 열립니다). 에뮬레이터는
탭이 화면에 그려지는 동안에만 돌아가므로, 다른 탭으로 가면 게스트가 멈춥니다.

## 게스트 환경

| 항목 | 값 |
|---|---|
| 커널 | Linux 6.12.40-kernellab, i686, 단일 CPU, 메모리 256 MB, `PREEMPT_DYNAMIC` |
| 빌드 | Buildroot 2026.08.2, 크로스 gcc 15.3.0, GNU ld 2.45.1 |
| 사용자 공간 | glibc 2.44, BusyBox v1.38.0, strace 7.1, GNU Make 4.4.1 |
| 게스트 컴파일러 | gcc 15.3.0 (`gcc (Linux Lab) 15.3.0`, 대상 `i686-buildroot-linux-gnu`), binutils 2.45.1 |
| 예제 수업 페이지 | 사용자 `student`, `/home/student/<수업>/` (소스와 미리 빌드된 실행 파일) |
| 커널 모듈 장 | `root`, 모듈 `/root/*.ko` 4개, 소스 `/root/src/` |
| 파일 올리기 | 페이지에서 올린 파일이 `/mnt/host`(9p)에 나타남 |

게스트 컴파일러는 기본 이미지가 아니라 별도의 9p 파일 시스템(`images/9p/`)으로 제공됩니다. 페이지는 부팅 때 파일
목록만 받고, 처음 컴파일할 때 필요한 파일을 HTTP로 내려받습니다(`gcc`·`binutils`·glibc 헤더와 라이브러리,
zstd 압축 약 17 MB). `make`는 기본 이미지에 들어 있습니다. 없는 것: `systemd`, `sudo`, `gdb`, `python3`, 네트워크.
에뮬레이터 안의 컴파일은 실제 PC보다 훨씬 느립니다.

## 내용 고치기

모든 경로는 상대 경로이고, 고친 뒤에는 생성기를 다시 실행합니다.

```bash
node scripts/gen-pages.mjs                 # 페이지 생성 + 내용 검사 + 링크 검사
```

- **예제 설명·실행 순서** — `examples-meta/<수업>.json`. 예제 이름은 사이트 전체에서 유일해야 하고, `source`는
  `course/` 기준 경로(= 게스트의 `/home/student/<source>`)입니다. `manual: true`는 직접 입력이 필요한 예제입니다.
- **강의 내용** — `class-notes/<수업>.html`. 생성기가 허용 태그(`h2 h3 p ul ol li pre code table a …`)와 예제 링크
  (`#ex=<이름>`)를 검사합니다. `<div>`, `<details>`, `class` 속성은 쓸 수 없습니다.
- **소스 분석** — `analysis/<수업>.json`. `title`, `intro`(트레이스로 확인한 호출을 먼저 요약)과 `reading` 항목들의
  배열입니다. 각 항목은 `title`, `file`(`src/` 기준), `lines`(`"3278-3298"`), `symbols`(뷰어의 교차 참조에 쓰이는
  심볼 이름), `text`(HTML 조각)로 이루어집니다.

  ```json
  { "title": { "ko": "vfs_create: 파일이 없을 때만 만든다" },
    "file": "fs/namei.c", "lines": "3278-3298",
    "symbols": ["vfs_create", "may_create"],
    "text": { "ko": "<p>…</p>" } }
  ```

  생성기는 범위가 파일 안에 있는지, `symbols`의 이름이 `src-index.json`에 있는지, 태그가 허용되는지를 검사하고
  하나라도 틀리면 파일을 전혀 쓰지 않습니다.
- **인용하는 커널 파일** — `src/`에 넣고 `src.manifest.json`의 해당 영역에 추가한 뒤 인덱스를 다시 만듭니다.
  `src/`의 파일은 linux-6.12.40 원본을 그대로 둔 것이라 줄 번호가 공식 트리와 같습니다.

  ```bash
  python3 scripts/gen-src-index.py --self-test   # 인덱서 규칙 시험
  python3 scripts/gen-src-index.py               # src/ → src-index.json (3 MB 이하)
  ```

- **장 구성·가상 머신 설정** — `chapters.json`, `site.json`. `redirects`에 옛 주소를 적으면 `pages-test`가 그 목적지를
  검사합니다.

예제의 소스를 바꾸면 이미지도 다시 만들어야 합니다(`sysprog/`, `exercises/`가 원본이고 `course/`는 그 사본입니다).

## 이미지 빌드

Docker가 있는 64비트 Linux에서 실행합니다. 호스트에 다른 패키지를 설치할 필요가 없습니다.

```bash
scripts/build-images.sh            # 전체 빌드 (처음 한 번: 툴체인 + 커널)
scripts/build-images.sh modules    # exercises/, sysprog/ 수정 후 해당 부분과 rootfs만
```

- Buildroot 체크아웃과 빌드 산출물은 `../linux-kernel-lab-build-glibc/`에 생깁니다(`WORK_DIR`로 변경 가능).
- 커널 모듈은 커널과 버전·설정이 정확히 일치해야 로드되므로, 그 디렉터리를 유지한 채 `modules`로 다시 빌드합니다.
- 커널 설정은 `buildroot-external/board/kernellab/linux.config`, Buildroot 설정은
  `buildroot-external/configs/kernellab_defconfig`입니다. 게스트 컴파일러는 `buildroot-external/package/native-toolchain/`입니다.
- 예제는 64비트 Ubuntu를 기준으로 작성되어 있어, 32비트에서 생기는 경고가 빌드를 막지 않도록 `-Werror`만 무력화합니다.

## 테스트

브라우저 없이 v86으로 이미지를 부팅해, 페이지와 같은 직렬 콘솔 셸에 명령을 입력합니다. 모두 사이트 루트에서
실행합니다.

```bash
node tests/pages-test.mjs              # 생성된 페이지: 링크·발췌·리다이렉트
node tests/boot-test.mjs               # 부팅 시간 + tests/boot.json 의 21가지 검사
node tests/examples-test.mjs           # 예제 112개의 실행 순서를 전부 실제로 실행 (기록은 tests/out/)
node tests/examples-test.mjs class12-01   # 한 수업만
```

`VERBOSE=1`을 주면 게스트 콘솔 출력이 보입니다. 머신이 바쁘면 `BOOT_TIMEOUT_MS`, `STEP_TIMEOUT_MS`를 늘립니다.
`tests/gcc-test.mjs`는 옛 구조의 시험이라 새 부팅 도우미(`tests/guest.mjs`)에 아직 맞추지 않았습니다.

## GitHub Pages 배포

저장소 **Settings → Pages → Deploy from a branch → `main` / `(root)`**. 모든 경로가 상대 경로이므로 저장소 이름과
무관하게 동작하고, `.nojekyll`이 있어 파일이 그대로 제공됩니다. GitHub Pages는 HTTP Range를 지원합니다.

## 검증 범위

- **예제 112개**: 이미지를 부팅해 ▶ 단계를 전부 실행하는 `examples-test`가 112/112 통과했습니다(2026-12-05 01:34
  기록, `docs/WORKLOG.md`). 이번 재구성에서 예제 단계와 이미지는 바꾸지 않았습니다.
- **부팅·페이지**: `boot-test`(21/21), `pages-test`, `gen-pages`의 내용·링크 검사는 재구성 뒤 다시 실행했습니다.
- **소스 분석 181항목**: 발췌 범위와 심볼 이름, 태그는 도구가 전부 검사했습니다. 해설은 각 수업의 `strace` 기록과
  코드를 근거로 쓰았지만, 전체를 사람이 처음부터 끝까지 대조하지는 않았습니다. 틀린 곳을 발견하면
  `analysis/<수업>.json`에서 해당 항목의 `text`만 고치면 됩니다.
- **브라우저**: Chromium 계열 데스크톱 브라우저에서 대표 장 몇 개를 열어 확인했습니다(`docs/screenshots/`).
  모바일 브라우저와 Safari, Firefox에서는 확인하지 않았습니다.
- **커널 모듈 실습**(`insmod`/`rmmod`/procfs/sysfs/문자 장치)은 21가지 부팅 검사에 포함되어 있습니다.
- 커널 소스는 kernel.org의 `linux-6.12.40.tar.xz`(sha256 `4811af13…92933`)에서 가져왔고, 이 사이트는 그 중
  118개 파일(13영역)만 싣습니다. 인용하지 않은 파일의 함수는 뷰어에서 찾을 수 없습니다.

## 제약

- v86은 32비트 단일 코어 에뮬레이터입니다. `long`과 `size_t`가 4바이트이고, CPU가 하나라 데이터 경쟁이 실제 장비보다
  드물게 나타납니다. 예제별 차이는 각 페이지의 주의 사항에 적혀 있습니다.
- 게스트 상태는 브라우저 메모리에만 있으며 새로고침하면 초기화됩니다. 정적 호스팅이라 서버 측 빌드·제출·채점
  기능은 없습니다.

## 라이선스

| 구성 요소 | 라이선스 | 위치 |
|---|---|---|
| Linux 커널 (bzImage) | GPL-2.0 | `images/bzImage` |
| 소스 분석에 인용한 커널 소스 | GPL-2.0 | `src/` |
| v86 (WASM 에뮬레이터) | BSD-2-Clause | `build/`, `build/LICENSE.v86` |
| xterm.js | MIT | `vendor/xterm/` |
| SeaBIOS (및 VGA BIOS) | LGPL-3.0 | `bios/` |
| Buildroot로 빌드한 사용자 공간 | BusyBox GPL-2.0, glibc LGPL-2.1+, strace LGPL-2.1+, GNU make GPL-3.0 | `images/rootfs.cpio.gz` |
| 게스트 툴체인 | gcc·binutils GPL-3.0, gmp·mpfr·mpc LGPL-3.0 | `images/9p/` |

바이너리를 공개 배포할 때는 대응 소스를 제공해야 합니다. 이 저장소의 Buildroot 설정과 `scripts/build-images.sh`로
동일한 소스를 내려받아 재현할 수 있습니다(`make legal-info`로 소스 묶음 생성 가능).

라이선스 원문은 `LICENSES/`에 모여 있다(색인 `LICENSES/README.md`). 커널은 `LICENSES/GPL-2.0.txt`·`Linux-COPYING.txt`·`Linux-syscall-note.txt`,
BusyBox는 `LICENSES/GPL-2.0.txt`, glibc·strace는 `LICENSES/LGPL-2.1.txt`, make·gcc·binutils는 `LICENSES/GPL-3.0.txt`
(GCC 런타임 라이브러리는 `LICENSES/GCC-exception-3.1.txt`), gmp·mpfr·mpc와 SeaBIOS는 `LICENSES/LGPL-3.0.txt`를 쓴다.
