# 키트(lab-kit) 결함 기록

`lab-kit`는 읽기 전용이므로 키트에 결함이 있으면 사이트 안의 복사본을 고쳐 쓰고 여기에 diff 를 남긴다.
키트를 다시 `kit-sync`하면 패치가 덮어써지므로 그때마다 다시 적용한다(키트 쪽이 고쳐지면 여기서 지운다).

## 현재 사이트 쪽 패치: 없음

`kit-sync`(2026-12-05 13:25) 뒤 `scripts/gen-src-index.py` 는 키트 판 그대로다.

### 키트에 반영되어 사라진 것 (기록)

1. `SYSCALL_DEFINEn(name, …)` 의 이름을 둘째 단어(첫 인자의 자료형)로 기록하던 결함 — 6.12.40 의 정의 793개가
   전부 `__do_sys_int` 따위로 기록됐다. 키트가 고쳐서 `__do_sys_name` 으로 기록한다.
2. 반환형만 앞 줄에 있는 함수 정의(`static ssize_t` / `pipe_read(…)`)를 색인하지 못하던 결함 — 키트가 고쳤다.

두 수정과 함께 `__SYSCALL_DEFINEx(n, name, …)` 와 전처리기 지시행 안의 줄 처리도 키트에 들어갔다.
그 결과 이 사이트의 인덱스에서 잘못된 심볼 `__do_sys_x`, `__do_sys_func` 이 사라졌고(7199 심볼, 614 KB),
`__ATTRIBUTE_GROUPS` 의 정의·사용 위치가 바뀌었다(키트가 더 정확해진 것).

재검증: `python3 scripts/gen-src-index.py --self-test`, `node scripts/gen-pages.mjs`(링크 검사까지 통과).

## 키트 쪽 변화(2026-12-06) — MINIX 가 찾은 결함이 키트에 반영되어 이 사이트에도 배포됨

- `js/vm.js`·`js/lab.js`·`tests/guest.mjs`: 에뮬레이터를 만든 직후 `labVm.afterCreate(vm, emulator)` 를 부른다
  (`machine.modemLines` 가 true 인 머신에서 UART 모뎀 선을 올린다. 이 사이트는 쓰지 않아 아무 일도 일어나지 않는다).
- `scripts/gen-src-index.py`: C 함수 정의 인식 — 서명 줄에 `{` 가 있는 한 줄짜리 정의와 서명이 8줄을 넘는 정의를 새로 보고,
  매크로 호출·어노테이션 줄(`EXPORT_SYMBOL_GPL`·`DEFINE_PER_CPU`·`DEFINE_RWLOCK`·`__printf`·`TASK_PFA_TEST`·`__releases`)과
  주석 속 `#define`(`SIGLOST`)을 함수에서 뺐다. 반환형 줄에 매크로가 있는 정의(`static __printf(6, 0) struct device *`)는
  이제 진짜 함수 이름(`device_create_groups_vargs`)으로 기록된다.
- 이 사이트 색인: 심볼 7199 → 7200 (정의 +20 / −30). `src-index.json` 을 다시 만들었고 `gen-pages`·`pages-test` 는 통과.
  분석 항목이 가리키던 심볼 가운데 사라진 것은 없다(`DEFINE_PER_CPU`·`EXPORT_SYMBOL_GPL` 등 8개가 색인에서 빠졌지만
  어떤 항목도 그 이름을 `symbols`·`<code>` 로 쓰지 않았다).
