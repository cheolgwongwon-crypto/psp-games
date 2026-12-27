# 🐎 DERBY PSP — 소니 PSP 경마 시뮬레이터

커펌된 **소니 PSP (PSP-1000 / 2000 / 3000)** 와 **PPSSPP** 에뮬레이터에서 실제로 동작하는
홈브루 경마 게임입니다. **DERBY DS**(닌텐도 DS 버전)의 게임 코드·그래픽·폰트를 그대로 가져와
PSP용 `EBOOT.PBP`로 포팅했고, C 언어 + [PSPSDK](https://github.com/pspdev/pspdev)로 빌드합니다.
이 프로젝트는 **`cheolgwongwon-crypto/psp-games`** 저장소의 **`derby`** 브랜치에 있습니다.

| 타이틀 | 베팅 화면 |
| --- | --- |
| ![타이틀](docs/screenshots/01_title.png) | ![베팅](docs/screenshots/02_betting.png) |
| **레이스 (CHEER 부스트)** | **결과** |
| ![레이스](docs/screenshots/03_race_cheer.png) | ![결과](docs/screenshots/04_result.png) |

*(스크린샷은 `source/game.c` · `psp_compositor.h` 를 PSP와 **완전히 같은 코드**로 PC에서 컴파일한
`tools/psp_preview.c`가 실제로 그린 480×272 화면입니다.)*

<p align="center">
  <img src="ICON0.PNG" width="288" alt="ICON0.PNG (XMB 아이콘)"> &nbsp; <img src="PIC1.PNG" width="480" alt="PIC1.PNG (XMB 배경그림)">
</p>

---

## 게임 소개

800m 잔디 트랙을 달리는 다섯 마리 말에 베팅하고, 경주 중 **CHEER!** 로 응원해서 고른 말을 부스트하는 경마 시뮬레이터입니다.
NDS의 세로 2화면(위: 경마장, 아래: 콘솔)을 PSP의 480×272 와이드 화면에 **나란히(좌: 경마장 / 우: 콘솔)**
배치하고, 위아래로 **타이틀 배너**와 **버튼 안내 스트립**을 붙였습니다.

- **왼쪽 패널 (경마장)**: 하늘 그라데이션, 구름, 언덕, 관중석과 깃발, 나무, 흰 울타리, 잔디 줄무늬 트랙 5개 레인,
  `200M` · `400M` · `600M` 표지판, `FINISH` 체커 결승선, 출발 게이트(적색→녹색 신호등), 갤로핑하는 말 5필
  (4프레임 다리 애니메이션 + 몸통 바운스, 기수 실크 색, 안장 번호), 전력질주 먼지 파티클,
  리더를 따라가는 스크롤 카메라, 상단 HUD(`RACE #`, 타이머, `1ST <선두 말>`)
- **오른쪽 패널 (콘솔)**: 베팅 화면(말 5필 목록 · 능력치 `SPD/STA/LCK` 바 · 배당 `x1.6~x6.5` · 전적 `W/L`),
  실시간 순위표(1~5위, 진행 바, 선두와의 거리 `+2.4M`), `CHEER!` 게이지, 결과 화면(우승마, 최종 순위·기록, 상금, 전적)
- **헤더**: `DERBY PSP` 타이틀 + 실시간 `BANK` · `RACE #` · `SOUND ON/MUTED` 표시
- **푸터**: 지금 상태에 맞는 버튼 안내 (예: 베팅 화면 `UP/DOWN HORSE`, `LEFT/RIGHT BET +/-100`, `L / R HALF / ALL`, `X RACE`)
- **소리**: PSP에는 NDS PSG 레지스터가 없어서 **소프트웨어 PSG 신디사이저**(`source/psp_audio.h`)로 다시 만들었습니다.
  44.1kHz 스테레오 16비트 PCM, 사각파(듀티 12.5/25/50%) + 선형 피치 스윕 + LFSR 노이즈 + 징글 시퀀서로
  NDS판과 같은 `SFX_MOVE · CLICK · BET · DENY · COUNT · GO · CHEER · FINISH · WIN · LOSE · REFILL · MUTE_ON` 를 냅니다.
  `SELECT` 로 음소거하면 즉시 모든 소리가 멈춥니다.
- **진행**: 첫 시작 자금 **1,000 G**. `RACES`, `WINS`, `BEST`(역대 최고 잔고) 기록. 잔고가 0원이 되면 `REFILL +500G`.

### 다섯 마리 말

| # | 이름 | 성향 | 특징 |
| --- | --- | --- | --- |
| 1 | `MINT COMET` | 밸런스형 | 민트/청록색 실크 |
| 2 | `RED THUNDER` | 선행형 | 최고 속도를 뽑지만 후반에 지침 |
| 3 | `GOLD 420` | 꾸준함형 | 안정적인 올라운더 (깜짝 이스터에그 숫자!) |
| 4 | `SHADOW BYTE` | 추입형 | 출발은 느리지만 후반 추입 |
| 5 | `LUCKY STAR` | 요행형 | 서지·스퍼트가 많은 도박마 |

매 레이스마다 말들의 `SPD / STA / LCK` 능력치가 새로 뽑히고, 그에 따라 배당(`x1.6 ~ x6.5`)도 다시 계산됩니다.
시드(RNG)는 PSP의 RTC(`sceKernelLibcTime`), 마이크로초 시스템 시계(`sceKernelGetSystemTimeLow/Wide`),
누르고 있는 버튼, 프레임 카운터를 타이틀 화면에서 매 프레임 섞어서 만듭니다.

### 경주 물리 (요약)

- 기본 속도 = `20.0 + 0.05 × SPD` m/s, 800m를 약 **35초**에 달립니다(카운트다운 3초 별도).
- **체력**: 속도에 비례해 소모되고, 25% 아래로 떨어지면 점점 느려집니다(최대 −28%). `STA`가 높을수록 늦게 지칩니다.
- **페이스 변화**: 1.2~2.5초마다 무작위로 ±3% 출렁입니다.
- **서지(자연 추진)** · **라스트 200m 스퍼트**: `LCK`가 높을수록 자주 터집니다.
- **응원 부스트**: 게이지가 가득 차면 `CHEER!` 로 약 1.7초 동안 **+6% 속도** 부스트(게이지 재충전 ~7.5초).

## 조작

PSP에는 터치스크린이 없으므로 모든 조작을 버튼과 아날로그 스틱으로 할 수 있습니다.

| 버튼 | 타이틀 | 베팅 화면 | 경주 중 | 결과 화면 |
| --- | --- | --- | --- | --- |
| **↑ / ↓** (또는 아날로그 스틱 상·하) | — | 말 선택 | — | — |
| **← / →** (또는 아날로그 스틱 좌·우) | — | 베팅 ±100 (길게 누르면 연속) | — | — |
| **L 트리거** | — | `HALF` (베팅 절반) | **CHEER!** | — |
| **R 트리거** | — | `ALL` (전액 베팅) | **CHEER!** | — |
| **X (크로스)** | 게임 시작 | `START RACE` (잔고 0이면 `REFILL`) | **CHEER!** | 다음 레이스 |
| **O (동그라미)** | — | — | **CHEER!** | 다음 레이스 |
| **START** | 게임 시작 | `START RACE` | — | 다음 레이스 |
| **SELECT** | 소리 켜기/끄기 | 소리 켜기/끄기 | 소리 켜기/끄기 | 소리 켜기/끄기 |
| **HOME** | 언제든 안전하게 XMB로 종료 | | | |

*(NDS판과 달리 PSP에서는 `A` 버튼이 `X(크로스)`, 터치 버튼이 `L/R 트리거`·`O`·`X`에 해당합니다.)*

## 설치 방법

### 실제 PSP (커펌 PSP-1000 / 2000 / 3000)
1. [Releases](../../releases) 또는 Actions의 `derby-psp-eboot` 아티팩트에서 **`EBOOT.PBP`** 를 내려받습니다.
2. 메모리스틱의 `ms0:/PSP/GAME/DERBY_PSP/` 폴더에 `EBOOT.PBP` 라는 이름 그대로 복사합니다. (폴더가 없으면 만드세요)
3. PSP XMB의 **게임 → 메모리스틱** 에서 **DERBY PSP** 아이콘을 실행합니다.
4. 게임 중 **HOME** 버튼을 누르면 XMB로 나갈 수 있습니다.

### PPSSPP (PC · Android · iOS)
- `EBOOT.PBP` 파일을 PPSSPP로 바로 열거나,
- 가상 메모리스틱의 `PSP/GAME/DERBY_PSP/EBOOT.PBP` 에 넣은 뒤 홈 화면의 **DERBY PSP** 아이콘을 누릅니다.
- PPSSPP 설정에서 **컨트롤러 → 아날로그 스틱** 을 켜 두면 스틱으로도 베팅·선택을 할 수 있습니다.

## 빌드 방법

### GitHub Actions (자동)
워크플로 원본은 **`ci/build.yml`** 입니다 (`.github/workflows/*` 에는 아직 넣지 않았습니다 — 저장소의 앱 토큰에 `workflows` 권한이 없어서입니다).

1. GitHub 웹 편집기나 `workflows` 권한이 있는 토큰으로 `ci/build.yml` 을 **`.github/workflows/build.yml`** 로 복사해 커밋합니다.
2. 그러면 `derby` 브랜치 푸시 · PR · `v*` 태그마다 **Actions → Build PSP EBOOT** 가 `pspdev/pspdev` Docker 이미지로 자동 빌드합니다.
3. 끝나면 아티팩트 **`derby-psp-eboot`** 에서 `EBOOT.PBP` 를 내려받습니다. `v1.0.0` 같은 태그를 푸시하면 Releases에 `EBOOT.PBP` 가 자동 게시됩니다.

핵심 단계는 Docker 한 줄입니다:

```bash
docker run --rm -v "$PWD:/work" -w /work pspdev/pspdev:latest sh -c "make"
```

### 로컬 Docker로 빌드
```bash
docker run --rm -v "$PWD:/work" -w /work pspdev/pspdev:latest sh -c "make"
# 결과: EBOOT.PBP, derby-psp.prx (PARAM.SFO 에 ICON0.PNG / PIC1.PNG 포함)
```

### PC에서 호스트 검증 (PSPSDK 없이)
```bash
ZIG=/workspace/.tools/zig/zig-x86_64-linux-0.17.1/zig tools/run_host_tests.sh
# 또는 평범한 gcc가 있으면: tools/run_host_tests.sh
```
이 스크립트가 순서대로 실행합니다:

| 단계 | 도구 | 확인하는 것 |
| --- | --- | --- |
| 1 | `tools/psp_preview.c` | 스크립트 입력으로 타이틀→베팅→카운트다운→레이스→결과→다음 레이스 10장의 480×272 화면 렌더 + `0xAABBGGRR` 채널 순서 검증 |
| 2 | `tools/audio_test.c` | 소프트웨어 PSG 신디사이저: 무음, `SFX_COUNT` 440Hz, `SFX_CHEER` 스윕(480→1420Hz)+노이즈, `SFX_WIN` 6음 징글(523→1568Hz), 13개 SFX 전부 무클리핑, 큐 FIFO |
| 3 | `tools/psp_stub/psp_runtime.c` | **진짜 `source/main_psp.c`** 를 PC에서 실행하는 "가짜 PSP" 런타임: 2810프레임 스크립트 입력, VRAM 더블버퍼(512 stride, 8888), HOME/종료 콜백으로 루프 종료 → `sceKernelExitGame()`, 오디오 스레드 채널 예약/해제, PCM 피크 17664(클리핑 없음) |
| 4 | `tools/make_icons.py` | `ICON0.PNG`(144×80) · `PIC1.PNG`(480×272) 생성 + `docs/screenshots/` 복사 |

## 소스 구성

| 파일 | 설명 |
| --- | --- |
| `source/main_psp.c` | **PSP 플랫폼 레이어**: 디스플레이(480×272 · 32비트 RGBA8888 · VRAM 더블버퍼), `sceDisplayWaitVblankStart()` 프레임 페이싱, 버튼·아날로그 스틱 매핑(`sceCtrl`), 오디오 스레드(`sceAudio`, 512샘플·44.1kHz·스테레오), HOME 종료 콜백(`sceKernelCreateCallback` + `sceKernelRegisterExitCallback` + 콜백 스레드), RTC·시스템 시계 기반 RNG 시드 |
| `source/psp_compositor.h` | **480×272 와이드 합성기** (하드웨어 무관, 호스트 도구와 공유): 두 장의 256×192 RGB555 화면을 `236×177`(정확히 59/64 = 92.1875% 배율, 2×2 영역(박스) 필터) 패널 2장으로 좌우 배치, 헤더/푸터/필/체커 리본/버튼 배지/`font.h` 5×7 픽셀 폰트 렌더 |
| `source/psp_audio.h` | **소프트웨어 PSG 신디사이저** (하드웨어 무관): 4보이스 사각파(듀티 1/8·2/8·4/8) + 선형 스윕 + 15비트 LFSR 노이즈 + 징글 시퀀서 + 값싼 릴리즈 테일, 메인→오디오 스레드 `SfxQueue` 링 버퍼 |
| `source/game.c` `.h` | DERBY DS의 게임 로직 + 256×192 렌더러 (PSP판은 화면 문구 5곳만 PSP 버튼 이름으로 수정) |
| `source/gfx.c` `.h` · `font.h` · `sprites.h` | DERBY DS의 소프트웨어 렌더러·5×7 폰트·말 스프라이트 (**DERBY DS와 바이트 단위로 동일**) |
| `Makefile` | PSPSDK 표준 Makefile (`BUILD_PRX=1`, `PSP_EBOOT_TITLE=DERBY PSP`, `PSP_EBOOT_ICON=ICON0.PNG`, `PSP_EBOOT_PIC1=PIC1.PNG`, `LIBS=-lpspaudio`) |
| `ci/build.yml` | GitHub Actions 워크플로 원본 (`pspdev/pspdev` Docker 빌드 → 아티팩트 `derby-psp-eboot` → `v*` 태그 Release). 저장소에 적용하려면 `.github/workflows/build.yml` 로 복사 |
| `tools/` | 호스트 검증 도구 (`psp_preview.c`, `audio_test.c`, `ppm2png.py`, `make_icons.py`, `run_host_tests.sh`, `psp_stub/`) |
| `ICON0.PNG` · `PIC1.PNG` | PSP XMB 아이콘(144×80)과 배경 그림(480×272) |

## 기술 메모

### PSP 32비트 픽셀 형식 (`0xAABBGGRR`)
PSP의 `PSP_DISPLAY_PIXEL_FORMAT_8888` 프레임버퍼는 리틀 엔디언 32비트 워드로
`0xAABBGGRR` 입니다. 즉 메모리 바이트 순서가 **R, G, B, A** 입니다.

```c
#define PSP_RGB(r, g, b) (0xFF000000u | ((uint32_t)(b) << 16) | ((uint32_t)(g) << 8) | (uint32_t)(r))
```

호스트 미리보기에서 실제로 검증한 값:

| 색 | 워드 | 메모리 바이트 | 결과 |
| --- | --- | --- | --- |
| `PSP_RGB(255, 0, 0)` | `0xFF0000FF` | `FF 00 00 FF` | R=255, G=0, B=0 ✅ |
| `PSP_RGB(0, 0, 255)` | `0xFFFF0000` | `00 00 FF FF` | R=0, G=0, B=255 ✅ |
| 헤더 금색 구분선 `PSP_RGB(255, 206, 64)` | `0xFF40CEFF` | `FF CE 40 FF` | R=255, G=206, B=64 ✅ (빨강·파랑 뒤바뀜 없음) |

미리보기 PNG는 이 **메모리 바이트를 그대로** PPM/PNG로 옮기므로, 스크린샷의 색이 곧 PSP가 표시할 색입니다.

### 화면 레이아웃 (480×272)
```
y   0.. 45   헤더   : DERBY PSP (금색 3배 폰트) · HORSE RACING * GOLD 420 EDITION · [BANK] [RACE] [SOUND ON]
y  47..225   패널   : 왼쪽 top_fb(경마장) 236×177 @ (2,48)   | 체커 리본 (x=238..241) | 오른쪽 bot_fb(콘솔) 236×177 @ (242,48)
y 226..271   푸터   : 상태별 버튼 범례 (배지 + 설명) · [SELECT] SOUND ON/MUTED · 800M | 5 HORSES
```
`236×177`은 `256×192`의 정확히 **59/64 배율**(`236×64 = 256×59`, `177×64 = 192×59`)이라 가로·세로 배율이 같습니다.
축소할 때 한 줄/한 칸을 건너뛰면 5×7 폰트의 획이 사라지므로, `pc_blit_panel()`은 목표 픽셀이 덮는 원본 구간
`[x·64/59, (x+1)·64/59)`을 정확히 가중 평균하는 **2×2 영역(박스) 필터**를 씁니다 — 모든 글자 행이 살아남고 픽셀 아트는 선명합니다.

### 더블 버퍼링
VRAM은 `0x04000000`(uncached)에서 시작하며, 프레임버퍼 2장을 `512×272` 워드(stride 512, 한 장 `0x88000` 바이트)로 나눠 씁니다.
매 프레임: 그린 버퍼에 `psp_compose()` → `sceDisplayWaitVblankStart()` → `sceDisplaySetFrameBuf(vram[cur], 512, PSP_DISPLAY_PIXEL_FORMAT_8888, PSP_DISPLAY_SETBUF_NEXTFRAME)` → `cur ^= 1`.
VBlank에 맞춰 넘기므로 60fps에서 찢어짐이 없습니다.

### 오디오
- 메인 스레드: `game_update()`가 큐에 넣은 `g->sfx[]` 를 `sfxq_push()` 로 오디오 큐에 넣기만 합니다 (락 없음, `volatile` 링 버퍼 32칸).
- 오디오 스레드(우선순위 `0x28`, 메인 스레드 `0x20`보다 낮음): `sceAudioChReserve(PSP_AUDIO_NEXT_CHANNEL, 512, PSP_AUDIO_FORMAT_STEREO)` → 이벤트 처리 → `synth_render()`(512 프레임 스테레오 S16) → `sceAudioOutputPannedBlocking(ch, PSP_AUDIO_VOLUME_MAX, PSP_AUDIO_VOLUME_MAX, buf)` (약 11.6ms 블로킹 = 자연스러운 페이스).
- NDS PSG 음색 대응: 볼륨 `vol<<6`(최대 진폭 6912), 보이스 4슬롯(0/1/3: 효과음, 2: 징글 시퀀서), 음소거 시 `synth_reset()` + 큐 비우기.
- 종료 시 `g_audio_run = 0` → `sceKernelDelayThread(50000)` 로 스레드가 채널을 놓을 시간을 준 뒤 `sceKernelExitGame()`.

### NDS판(DERBY DS)과의 차이
- `source/game.h`, `gfx.h`, `gfx.c`, `font.h`, `sprites.h` 는 **DERBY DS와 바이트 단위로 동일**합니다.
- `source/game.c` 는 화면에 뜨는 버튼 안내 문구 **5곳**만 PSP 버튼 이름으로 바꿨습니다:
  `TAP OR PRESS A TO START` → `PRESS X OR START TO PLAY`,
  `START RACE (A)` → `START RACE (X)`, `CHEER! (A)` → `CHEER! (X / O)`,
  `BOOST READY - TAP HERE OR PRESS A` → `BOOST READY - PRESS X / O / L / R`,
  `NEXT RACE (A)` → `NEXT RACE (X / O)`.
  로직과 렌더링은 한 줄도 바꾸지 않았습니다.
- PSP에는 터치가 없으므로 터치 입력(`in.touch*`)은 항상 0으로 들어가고, 터치 전용 동작은 모두 버튼으로 대체됩니다
  (말 선택 `↑↓`, 베팅 `-100/+100/HALF/ALL` = `←`/`→`/`L`/`R`, `START RACE`/`REFILL` = `X`/`START`, `CHEER` = `X`/`O`/`L`/`R`, 다음 레이스 = `X`/`O`/`START`, 음소거 = `SELECT`).

---

## 라이선스 / 출처
- 게임 코드·그래픽: DERBY DS (`cheolgwongwon-crypto/ds-horse-racing`) — 같은 제작자의 NDS 홈브루를 PSP용으로 포팅.
- 빌드 도구: [pspdev/pspdev](https://github.com/pspdev/pspdev) (PSPSDK), [PSP Homebrew](https://pspdev.github.io/).
