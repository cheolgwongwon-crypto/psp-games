# 💚 TREVOR PET PSP v1.1.0 — 민트 '트래버(ㅌ)' 다락방 다마고치 (Sony PSP 홈브루)

커펌된 **소니 PSP (PSP-1000 ~ 3000)** 와 **PPSSPP** 에서 동작하는 홈브루 가상 펫 게임입니다.
[Nintendo DS/DSi용 **TREVOR PET DS v1.1.0**](https://github.com/cheolgwongwon-crypto/trevor-pet-ds) 의
게임 로직·렌더러(`game.c` · `gfx.c`)를 그대로 가져와, PSP의 **480×272 와이드스크린**에
왼쪽 = 민트 다락방(위 화면) · 오른쪽 = 터치 콘솔(아래 화면)을 나란히 놓고,
**PSP 버튼 조작**과 **메모리스틱 세이브**로 즐기도록 포팅했습니다.

`DERBY PSP`에서 검증을 마친 PSP 플랫폼 구조(`0xAABBGGRR` 32비트 VRAM 더블버퍼,
59/64 박스 필터 패널 합성기, `sceAudio` 소프트웨어 PSG 사운드 스레드, HOME 종료 콜백)를
그대로 재사용했습니다. **이 저장소(`psp-games`)의 `trevor-pet` 브랜치**가 TREVOR PET PSP이고,
`derby` 브랜치에는 **DERBY PSP**가 들어 있습니다.

| 타이틀 | 알 & 아기 트래버 |
| --- | --- |
| ![타이틀](docs/screenshots/01_title.png) | ![아기 방](docs/screenshots/03_baby_room.png) |
| **SHOP — 액세서리** | **산타 모자 룩** |
| ![SHOP](docs/screenshots/04_shop.png) | ![산타](docs/screenshots/05_santa_hat.png) |
| **GOLD 420 테마 다락방** | **PLAY 미니게임 선택** |
| ![골드방](docs/screenshots/06_gold_theme.png) | ![선택](docs/screenshots/07_play_picker.png) |
| **`JUMP!` 루프탑 호퍼** | **`CATCH!` 미니게임** |
| ![점프](docs/screenshots/08_jump_minigame.png) | ![캐치](docs/screenshots/09_catch_minigame.png) |
| **STATS 패널 (PSP 범례)** | **△ 수동 SAVE → SAVED!** |
| ![스탯](docs/screenshots/10_stats_panel.png) | ![저장](docs/screenshots/11_stats_saved.png) |
| **떠다니는 GIFT! 이벤트** | **잠자기 (밤 다락방)** |
| ![선물](docs/screenshots/12_gift_event.png) | ![밤](docs/screenshots/13_sleep_night.png) |

*(모든 스크린샷은 PSP 바이너리와 **완전히 같은** `source/game.c` · `source/gfx.c` ·
`source/psp_compositor.h` 를 PC에서 컴파일한 `tools/psp_preview.c` 로 찍은 실제 480×272 프레임입니다.
왼쪽 236×177 = 다락방(위 화면), 오른쪽 236×177 = 콘솔(아래 화면))*

---

## TREVOR PET DS v1.1.0 기능을 PSP에서 그대로

- **알 → BABY → KID → PRO 진화**, 밥·놀이·청소·잠·쓰다듬기, 기분·능력치 감소, 3×2 큰 버튼 콘솔
- **`SHOP`** — 액세서리(`AUTO`/`CROWN`/`SHADES`/`PHONES`/`SANTA`) · 다락방 테마(`MINT`/`BERRY`/`NIGHT`/`GOLD`) · 특별 간식(`STRAWBERRY CAKE`, `GOLDEN 420 CARROT`)
- **떠다니는 `GIFT!` 이벤트** — 선물 상자 / 황금 `420` 코인, `□`(또는 `X`)로 터뜨리기
- **두 미니게임** — `CATCH!`(하트·별·420 받아먹기) 와 `JUMP!`(2단 점프 루프탑 호퍼, 20초)
- **`STATS`** — 능력치·기록·다음 진화·`420 CLUB`, 수동 `SAVE`, 두 번 확인 `RESET EGG`

### PSP에서 달라진 점

1. **와이드스크린 480×272 합성기** (`source/psp_compositor.h`)
   - 위/아래 256×192 화면을 59/64(2×2 박스 필터)로 줄여 좌우에 나란히 배치
   - 민트/골드 헤더(코인·레벨·단계·소리·현재 팝업/미니게임 배지)와 **상황별 PSP 버튼 범례**가 있는 푸터
   - PSP 8888 VRAM 레이아웃 `0xAABBGGRR` (메모리 바이트 순서 R,G,B,A) — 채널 스왑 없음
2. **터치스크린 → 버튼 조작** (`source/main_psp.c` + `source/game.c` 19줄 추가)
   - NDS의 터치 버튼·슬라이더·탭 UI를 D-pad / X / O / □ / △ / L / R / START / SELECT 로 100% 대체
   - 터치 전용이던 `STATS`의 **SAVE**와 **RESET EGG**만 PSP 버튼을 새로 매핑했습니다:
     `△`(TRIANGLE) = 수동 SAVE, `□`(SQUARE) = RESET EGG(두 번 눌러 확인).
     `game.c` 변경은 이 19줄뿐이고 `game.h`·`gfx.c`·`gfx.h`·`font.h`·`sprites.h` 는 DS판과 바이트 단위로 동일합니다.
3. **소프트웨어 PSG 사운드** (`source/psp_audio.h`)
   - NDS PSG 하드웨어 대신 `sceAudio` 저우선순위 스레드에서 44.1 kHz 스테레오 16비트 PCM 생성
   - DS판 `handle_sfx()`의 22개 효과음(이동·클릭·밥·쓰담·청소·잠·기상·부화·진화·레벨업·코인·점프·구매·저장·선물 등)과 징글 6종을 음 하나까지 동일하게 재현
   - `SELECT` 로 음소거 (즉시 모든 목소리 정지)
4. **메모리스틱 세이브 / 로드** — `trevor_pet.sav`
   - `EBOOT.PBP` 와 같은 폴더(`ms0:/PSP/GAME/TREVOR_PET_PSP/trevor_pet.sav`)에 저장 · PPSSPP에서는 그 폴더의 `memstick/PSP/GAME/TREVOR_PET_PSP/trevor_pet.sav`
   - DS판과 **완전히 같은 126바이트 `TRVP` v1 + CRC32** 포맷 (`game_export_save`/`game_import_save` 재사용) — DS판 세이브 파일과도 서로 호환됩니다
   - 저장 시점: 부화·진화·미니게임 결과·SHOP 구매/착용/간식·잠자기/기상·`RESET EGG`·`△` 수동 SAVE·변경 시 30초 주기 자동 저장·**HOME 종료 시 마지막 저장**
   - 임시 파일(`trevor_pet.tmp`)에 쓴 뒤 `rename` 교체(실패 시 직접 쓰기 폴백), 로드 시 매직·버전·크기·CRC·모든 수치 범위 검증
5. **XMB 아트워크** — `ICON0.PNG` (144×80, 산타 모자 트래버 + 금색 `TREVOR PET` 배지) · `PIC1.PNG` (480×272 타이틀)

---

## 조작 (PSP)

| 상황 | PSP 버튼 |
| --- | --- |
| 타이틀 | `X` / `START` 로 시작 (세이브가 있으면 `CONTINUE`) |
| 방 — 버튼 고르기 | `← → ↑ ↓` (또는 아날로그 스틱) 이동 · `X` 실행 |
| SHOP 열기 | **`L` / `R`** (STATS 안에서도 `L`/`R`) · 코인 배지를 탭하던 NDS와 동일 |
| SHOP 안 | `← → ↑ ↓` 카드 이동 · `X` 구매/착용 · `L`/`R` 탭 전환 · `O` 닫기 |
| STATS | `START` 열기 · `O`/`X` 닫기 · **`△` 수동 SAVE** · **`□` RESET EGG (두 번)** · `L`/`R` SHOP |
| PLAY 미니게임 고르기 | `PLAY` 선택 후 `X` → `← →` 로 `CATCH!`/`JUMP!` · `X` 시작 · `O` 취소 |
| `CATCH!` 이동 | `←` `→` 를 누르고 있기 · **아날로그 스틱 좌우**로도 부드럽게 이동 |
| `JUMP!` 점프 | `X` 또는 `↑` (공중에서 한 번 더 = 2단 점프) — `□`도 점프 |
| 미니게임 결과 | `X` 다시 하기(AGAIN) · `O` 그만두기(DONE) |
| 떠다니는 `GIFT!` | **`□`** (또는 `X`) 로 빠르게 터뜨리기 |
| 음소거 | `SELECT` |
| 종료 | `HOME` — 남은 진행을 세이브한 뒤 XMB로 안전하게 복귀 |

NDS판 미니게임 화면 안의 `A`/`B` 글자는 PSP에서는 `X`/`O` 에 해당합니다.
(화면 아래 PSP 푸터 범례가 항상 현재 상황의 버튼을 알려 줍니다.)

---

## PSP에 넣는 방법

### 커펌 PSP (메모리스틱)

1. GitHub **Releases**(태그 `v*`) 또는 Actions 아티팩트(`trevor-pet-psp-eboot`)에서 **`EBOOT.PBP`** 를 내려받습니다.
2. 메모리스틱에 **`ms0:/PSP/GAME/TREVOR_PET_PSP/`** 폴더를 만들고 그 안에 `EBOOT.PBP` 라는 이름 그대로 복사합니다.
3. PSP XMB의 **게임 → 메모리스틱** 에서 **TREVOR PET PSP** (산타 모자 트래버 아이콘)를 실행합니다.
4. 첫 플레이 후 같은 폴더에 **`trevor_pet.sav`** 가 자동으로 생깁니다. 다음 실행 때 타이틀에서 `X` 로 `CONTINUE` 하세요.

### PPSSPP (PC · Android · iOS)

- PPSSPP에서 `EBOOT.PBP` 파일을 직접 열거나, `PSP/GAME/TREVOR_PET_PSP/EBOOT.PBP` 폴더째 `memstick` 에 넣으면 됩니다.
- 세이브는 PPSSPP의 `memstick/PSP/GAME/TREVOR_PET_PSP/trevor_pet.sav` 에 저장됩니다.
- 키 매핑: PPSSPP 기본 키보드 매핑(방향키·`Z`=X·`X`=O·`S`=□·`W`=△·`Q`/`E`=L/R·`Enter`=START·`V`=SELECT) 그대로 동작합니다.

---

## 빌드

### GitHub Actions (pspdev/pspdev Docker)

이 브랜치의 `ci/build.yml` 이 그대로 워크플로 파일입니다. (앱 토큰에 `workflows` 권한이 없어 `.github/workflows/` 는
푸시하지 않았습니다 — GitHub 웹에서 `.github/workflows/main.yml` 로 복사해 커밋하면 됩니다.
복사본: `downloads/trevor-pet-psp-build.yml`.)

- `ubuntu-latest` 에서 `docker run --rm -v "$GITHUB_WORKSPACE:/work" -w /work pspdev/pspdev:latest sh -c "make"` 로 빌드
- **`EBOOT.PBP`** 와 `.sha256` 를 아티팩트 `trevor-pet-psp-eboot` 로 업로드
- **`v*` 태그**를 푸시하면 GitHub Release를 만들고 `EBOOT.PBP` 첨부

```bash
# 새 버전 릴리스
git tag v1.1.0
git push origin v1.1.0
```

### Docker 한 줄 빌드

```bash
docker run --rm -v "$PWD:/work" -w /work pspdev/pspdev:latest sh -c "make"
# -> EBOOT.PBP (ICON0.PNG / PIC1.PNG 포함)
```

### PSPSDK 직접 설치 후

```bash
export PSPDEV=/usr/local/pspdev
export PATH=$PATH:$PSPDEV/bin
make -j$(nproc)
```

`Makefile` 은 표준 PSPSDK `build.mak` 을 사용합니다 (`BUILD_PRX=1`, `TARGET=trevor-pet-psp`,
`PSP_EBOOT_TITLE=TREVOR PET PSP`, `LIBS=-lpspaudio`, `-std=gnu99 -O2 -Wall -Wextra`).

---

## 호스트 미리보기 · 검증

ROM과 **같은** `source/game.c` · `source/gfx.c` · `source/psp_compositor.h` 를 PC에서 컴파일합니다 (Zig, GCC, Clang 아무거나).

```bash
mkdir -p shots build
zig cc -std=gnu99 -O2 -Wall -Wextra -Werror -o build/psp_preview tools/psp_preview.c source/game.c source/gfx.c
./build/psp_preview shots          # 480x272 PPM 25장 + 채널/프레임 셀프테스트
python3 tools/ppm2png.py shots     # shots/*.ppm -> shots/*.png (1:1, Pillow)
python3 tools/make_icons.py shots .  # ICON0.PNG / PIC1.PNG + docs/screenshots
```

### 실제 `source/main_psp.c` 를 PC에서 실행하는 "가짜 PSP" 테스트

`tools/psp_stub/` 은 PSPSDK 헤더를 대신하는 작은 호스트 스텁으로, **`main_psp.c` 원본을 그대로**
컴파일·실행해서 디스플레이 모드·VRAM 더블버퍼·컨트롤러 스크립트·오디오 스레드·HOME 종료 콜백·
**실제 파일 I/O(`trevor_pet.sav`)** 까지 검증합니다.

```bash
zig cc -std=gnu99 -O2 -Wall -Wextra -Werror -DPSP_HOST_TEST -Dmain=psp_main \
        -I tools/psp_stub -c source/main_psp.c -o build/main_psp_host.o
zig cc -std=gnu99 -O2 -Wall -Wextra -Werror -I tools/psp_stub \
        tools/psp_stub/psp_runtime.c build/main_psp_host.o source/game.c source/gfx.c \
        -o build/psp_host_test -lpthread
mkdir -p build/host && cd build/host && ../psp_host_test .
# -> HOST RUN RESULT: ALL CHECKS PASSED (trevor_pet.sav 126 B, TRVP 생성 확인)
# 같은 폴더에서 한 번 더 실행하면 저장된 아기 트래버로 "TAP TO CONTINUE!" 로드 확인
```

### 검증 결과 (이 저장소에서 실제로 실행)

- **호스트 컴파일**: `game.c` · `gfx.c` · `psp_preview.c` · `main_psp.c` 모두 `-std=gnu99 -O2 -Wall -Wextra -Werror` 경고 0
- **채널 셀프테스트**: `PSP_RGB(255,0,0) == 0xFF0000FF` (메모리 바이트 `FF 00 00 FF`), `PSP_RGB(0,0,255) == 0xFFFF0000` — R/B 스왑 없음
- **프레임 셀프테스트**: 금색 구분선(44행)이 `RGB(255,206,64)` 로 정확히 출력
- **버튼 전체 경로**: 타이틀 → 알 부화 → 밥/쓰담/청소 → PLAY 픽커(CATCH!) → KID 진화 → 잠자기 → PRO →
  `L` SHOP → 산타 모자 구매/착용 → `R` 테마 탭 → GOLD 테마 구매 → `START` STATS → **`△` 수동 SAVE → `SAVED!` 토스트**
  → `□` RESET 무장 확인 → `□` GIFT 팝 → JUMP! 미니게임/결과 → `SELECT` 음소거, 전부 통과 (`RESULT: ALL CHECKS PASSED`)
- **main_psp.c 가짜 PSP 실행**: `sceDisplaySetMode(480,272)`, SetFrameBuf 2812회 모두 정상 인자(더블버퍼·stride 512·8888),
  HOME 종료 콜백 → `sceKernelExitGame()`, 오디오 채널 예약/해제, PCM 피크 15616(비클리핑),
  **실제 `trevor_pet.sav` 126바이트 `TRVP` 파일 생성** + **재실행 시 로드(CONTINUE)** 확인 — `ALL CHECKS PASSED`
- **화면 검수**: `shots/` 의 25장(타이틀·아기 방·산타 모자·SHOP·GOLD 테마·JUMP!/CATCH!·STATS/SAVED!·GIFT! 등)을 직접 열어
  글자 선명도·겹침 없음·색상 정확도 확인
- **아직 검증하지 못한 것**: 실제 **pspdev `EBOOT.PBP` 빌드**와 실기기/PPSSPP 실행은
  `.github/workflows/` 가 아직 브랜치에 없어 Actions 빌드 전입니다. 워크플로를 추가해 푸시하면 `EBOOT.PBP` 가 만들어집니다.

---

## 프로젝트 구조

```
source/
  main_psp.c        PSP 플랫폼 레이어: 480×272 8888 VRAM 더블버퍼, 컨트롤러 매핑, sceAudio 스레드,
                    메모리스틱 세이브(trevor_pet.sav) 읽기/쓰기·자동 저장, HOME 종료 콜백, RNG 시드
  psp_compositor.h  480×272 와이드스크린 합성기 (헤더/푸터/상황별 버튼 범례/59/64 박스 필터)
  psp_audio.h       소프트웨어 PSG 신스 (22개 SFX + 6개 징글, 44.1 kHz 스테레오 PCM)
  game.h/.c         TREVOR PET DS v1.1.0 게임 상태·로직·두 화면 렌더러 (PSP 버튼 19줄 추가 외 동일)
  gfx.h/.c          256×192 소프트웨어 렌더러 (DS판과 바이트 단위 동일)
  font.h            5×7 ASCII 비트맵 폰트 (동일)
  sprites.h         오니기리·비구름·벌레·스피커 ASCII 스프라이트 (동일)
tools/
  psp_preview.c     PC용 480×272 스크린샷 하네스 + 채널/프레임 셀프테스트
  ppm2png.py        PPM → 1:1 PNG 변환 (Pillow)
  make_icons.py     ICON0.PNG (144×80) · PIC1.PNG (480×272) · docs/screenshots 생성
  psp_stub/         main_psp.c 를 PC에서 실행하는 가짜 PSP 런타임 (PSPSDK 헤더 스텁)
ICON0.PNG           PSP XMB 아이콘 (144×80, 산타 모자 트래버 + TREVOR PET 배지)
PIC1.PNG            PSP XMB 배경 (480×272 타이틀)
shots/              미리보기 480×272 PNG 스크린샷 + ICON0.PNG/PIC1.PNG 사본
docs/screenshots/   README용 스크린샷 14장
ci/build.yml        GitHub Actions 워크플로 (pspdev/pspdev Docker, EBOOT.PBP 아티팩트/릴리스)
Makefile            PSPSDK 표준 Makefile (TARGET := trevor-pet-psp, BUILD_PRX = 1)
```

## 라이선스 · 크레딧

- 게임 코드: cheolgwongwon-crypto (`@cheolgwongwon-crypto`) — TREVOR PET DS v1.1.0 포팅
- PSP 포트: 같은 `game.c` / `gfx.c` 를 공유하는 `DERBY PSP` 아키텍처 재사용
- 빌드: [pspdev](https://github.com/pspdev) PSPSDK (pspdev/pspdev Docker 이미지, zlib license)
- 🌱 `420` — 깜짝 이스터에그 💚
