# 💚 TREVOR PET PSP v1.4.0 Korean Edition — 민트 '트래버(ㅌ)' 다락방 다마고치 · 완성품 앱 갤러리 & 수익 시스템

커펌된 **소니 PSP (PSP-1000 ~ 3000)** 와 **PPSSPP** 에서 동작하는 홈브루 가상 펫 게임입니다.
[Nintendo DS/DSi용 **TREVOR PET DS v1.4.0**](https://github.com/cheolgwongwon-crypto/trevor-pet-ds) 의
게임 로직·렌더러·한글 엔진(`game.c` · `game.h` · `gfx.c` · `gfx.h` · `font_kr.h` · `font.h` · `sprites.h`)을 **바이트 단위 그대로** 가져와,
PSP의 **480×272 와이드스크린**에 왼쪽 = 민트 다락방(위 화면) · 오른쪽 = 콘솔(아래 화면)을 나란히 놓고,
**PSP 버튼 조작**과 **메모리스틱 세이브**로 즐기도록 포팅했습니다.

**v1.4.0 Korean Edition** — 트래버가 코딩으로 완성해 이름 지어 출시한 앱들(`트래버OS`·`420앱`…)이 **앱 갤러리**에 쌓이고,
15초마다 스스로 **다운로드와 코인을 벌어옵니다**! 쇼츠를 보면 방금 본 쇼츠 후기를 자랑하고, 세이브를 이어하면 트래버가
**"앗... 당신은 이름이 뭐였죠?"** 하고 주인 이름을 물어봅니다. 조합형(`Johab`) 한글 엔진으로 **현대 한글 11,172자 전부**를 그립니다.

| 🎮 미니게임 5종 | 🏠 다락방 꾸미기 | 👑 꾸미기 11종 · 숨은 진화 3종 |
| --- | --- | --- |
| 캐치! · 점프! · **기억력!** · **리듬 탭!** · **가위바위보!** | 가구 상점 6종(포근 침대·레트로 TV·초록 화분·게임기·작은 어항·네온 420) 구매·배치 | 코스튬 10종+기본, 2쪽 페이지, **황금 왕·사이버 420·우주 트래버** + 진화 도감 |
| 🌦️ 날씨 5종 | 🏆 업적 12종 · 도감 | 🤖 자율 행동 + 이름 짓기 |
| 맑음·비·눈·노을·무지개, 자동 순환 + 상태 화면에서 변경 | 코인 보상 + 팝업 배너, 상태 화면 **`상태 / 업적 / 도감 / 앱` 4탭** | **코딩**(완성품 자랑 → 이름 짓기 → `출시!` +42코인), **TV 보기**, **쇼츠 보기**(후기 자랑), **게임기** |

**세이브 `TRVP` v3(336바이트 + CRC32)** 로 확장하고, 기존 **v1.1.0 126바이트 `TRVP` v1 · v1.3.0 192바이트 `TRVP` v2 세이브는 100% 자동 마이그레이션**됩니다.

---

## 🔄 DSi ↔ PSP/PPSSPP 크로스 세이브 — `trevor_pet.sav` 하나만 복사!

1. **DSi SD 카드 → PSP/PPSSPP**: DSi의 `trevor_pet.sav`(336바이트 `TRVP` v3)를 그대로 `ms0:/PSP/GAME/TREVOR_PET_PSP/trevor_pet.sav` 에 덮어쓰면 레벨·코인·가구·코스튬·숨은 진화·앱 갤러리 8슬롯·쇼츠 후기·주인 이름까지 **그대로 이어서** 플레이됩니다.
2. **PSP/PPSSPP → DSi**: PSP에서 저장한 `trevor_pet.sav`를 DSi SD 카드의 같은 폴더로 복사해도 그대로 이어집니다 — 두 기기 모두 **리틀엔디안**, **동일한 `TRVP` v3 바이트 레이아웃 + CRC32**, 추가 래퍼/헤더 없음.
3. **옛 세이브도 OK**: 1.1.0/1.2.0(`TRVP` v1, 126B)·1.3.0(`TRVP` v2, 192B) 세이브를 넣으면 PSP가 자동으로 v3로 올리고 주인 이름만 한 번 물어봅니다.

> 검증: DS v1.4.0과 PSP v1.4.0이 각각 만든 v3 세이브가 **SHA-256까지 바이트 단위로 동일**하고(`8cfe59c8…`), 서로의 로더로 읽어 모든 필드를 똑같이 복원하며, 다시 저장한 336바이트도 동일합니다. 실제 `source/main_psp.c`의 `save_read_file()`/`save_write_file()`로도 DS v3·DS v1.1.0 v1·DS v1.3.0 v2 세이브를 읽고 v3로 되쓰는 왕복 검사를 통과했습니다 (`tools/cross_save_test.sh`).

---

## 스크린샷 (실제 PSP 480×272 프레임)

*(모든 스크린샷은 PSP 바이너리와 **완전히 같은** `source/game.c` · `source/gfx.c` · `source/font_kr.h` · `source/psp_compositor.h` 를 PC에서 컴파일한 `tools/psp_preview.c` 로 찍은 실제 480×272 프레임입니다. 왼쪽 236×177 = 다락방(위 화면), 오른쪽 236×177 = 콘솔(아래 화면))*

| 타이틀 | 알 & 아기 트래버 |
| --- | --- |
| ![타이틀](docs/screenshots/01_title.png) | ![아기 방](docs/screenshots/03_baby_room.png) |
| **미니게임 고르기 — 5종** | **`CATCH!` 미니게임** |
| ![픽커](docs/screenshots/04_play_picker_cards.png) | ![캐치](docs/screenshots/05_catch_minigame.png) |
| **`기억력!` 카드 짝맞추기** | **`리듬 탭!`** |
| ![기억력](docs/screenshots/07_memory_game.png) | ![리듬](docs/screenshots/08_rhythm_game.png) |
| **`가위바위보!` 5판 승부** | **가구 상점 (4탭)** |
| ![가위바위보](docs/screenshots/09_rps_game.png) | ![가구상점](docs/screenshots/10_shop_furn.png) |
| **가구 6종 + 비 오는 다락방** | **무지개 날씨** |
| ![꾸민방](docs/screenshots/11_room_furnished_rain.png) | ![무지개](docs/screenshots/12_room_weather_rainbow.png) |
| **산타 모자 룩** | **꾸미기 2쪽 페이지 (△/□)** |
| ![산타](docs/screenshots/13_santa_hat.png) | ![꾸미기2](docs/screenshots/14_shop_acc_page2.png) |
| **마법사 모자** | **숨은 진화 — 우주 트래버** |
| ![마법사](docs/screenshots/15_costume_wizard.png) | ![우주](docs/screenshots/16_secret_space.png) |
| **상태 화면 (4탭 중 상태)** | **업적 12종** |
| ![상태](docs/screenshots/17_stats_panel.png) | ![업적](docs/screenshots/18_stats_ach.png) |
| **도감 (진화·날씨·기록·쇼츠)** | **앱 갤러리 (빈 상태)** |
| ![도감](docs/screenshots/19_stats_codex.png) | ![앱빈](docs/screenshots/20_apps_empty.png) |
| **앱 갤러리 — 4앱 + 미수령 수익** | **`수령!` — 수익 +137 코인!** |
| ![앱갤러리](docs/screenshots/21_apps_gallery.png) | ![수령](docs/screenshots/22_apps_claimed.png) |
| **`업데이트!` — 420앱 v1.11** | **8/8 가득 — 2쪽 페이지** |
| ![업데이트](docs/screenshots/23_apps_upgraded.png) | ![8앱](docs/screenshots/24_apps_full_page2.png) |
| **방 화면 `CLAIM` 수익 배지** | **자율 행동 — 코딩 중!** |
| ![수익배지](docs/screenshots/25_income_badge.png) | ![코딩](docs/screenshots/26_act_coding.png) |
| **코딩 완성품 자랑 — 완성했어!** | **이름 짓기 메뉴 — TR42** |
| ![완성품](docs/screenshots/27_product_showcase.png) | ![이름메뉴](docs/screenshots/28_name_menu_typed.png) |
| **`TR42 출시!` +42 코인** | **자율 행동 — 쇼츠 보기** |
| ![출시](docs/screenshots/29_product_release.png) | ![쇼츠](docs/screenshots/30_act_shorts.png) |
| **쇼츠 후기 — `버그 잡는 강아지 꿀잼`** | **도감 — `쇼츠 12회 · 최근: …`** |
| ![쇼츠후기](docs/screenshots/31_shorts_review.png) | ![쇼츠도감](docs/screenshots/32_stats_codex_shorts.png) |
| **v2→v3 마이그레이션 — `앗... 당신은 이름이 뭐였죠?`** | **주인 이름 선택 — `권은우`** |
| ![주인이름요청](docs/screenshots/33_owner_prompt.png) | ![주인이름입력](docs/screenshots/34_owner_typed.png) |
| **`반가워요, 권은우!`** | **마이그레이션된 갤러리 + `권은우님`** |
| ![반가워요](docs/screenshots/35_owner_confirmed.png) | ![이주갤러리](docs/screenshots/36_apps_migrated_owner.png) |
| **잠자기 (밤 다락방 · 쿨쿨)** | **떠다니는 GIFT! 이벤트** |
| ![잠자기](docs/screenshots/37_sleep_night.png) | ![선물](docs/screenshots/38_gift_event.png) |
| **△ 수동 SAVE → SAVED!** | **SELECT 음소거** |
| ![저장](docs/screenshots/39_stats_saved.png) | ![음소거](docs/screenshots/40_muted_room.png) |

40장 전체는 [`docs/screenshots/`](docs/screenshots) 에, 480×272 원본 PNG/PPM은 [`shots/`](shots) 에 있습니다.

---

## TREVOR PET DS v1.4.0 기능을 PSP에서 그대로

- **조합형(`Johab`) 한글 엔진** — 현대 한글 11,172자(초성 19 × 중성 21 × 종성 27) + ㅌ(U+314C) + `·`(U+00B7), `쿨쿨`/`깨우기` 폰트 폴리시 포함, 두부(□) 0개
- **알 → BABY → KID → PRO 진화**, 밥·놀이·청소·잠·쓰다듬기, 기분·능력치 감소, 3×2 큰 버튼 콘솔
- **미니게임 5종** — `캐치!` · `점프!`(2단 점프) · **`기억력!`**(4×2 카드 짝맞추기) · **`리듬 탭!`**(420 피버) · **`가위바위보!`**(5판 승부)
- **`SHOP` 4탭** — 꾸미기 11종(2쪽 페이지) · 테마 4종(MINT/BERRY/NIGHT/GOLD) · **가구 6종** · 특별 간식 2종
- **숨은 진화 3종** — 황금 왕 · 사이버 420 · 우주 트래버 + 진화 도감
- **날씨 5종** — 맑음 / 비 / 눈 / 노을 / 무지개, 자동 순환 + 상태 화면에서 수동 변경
- **업적 12종** — 코인 보상 + 팝업 배너
- **자율 행동** — 코딩(완성품 자랑 → 이름 짓기 → `출시!` +42코인 → 앱 갤러리 등록) · TV 보기 · 쇼츠 보기(후기 10종) · 게임기
- **앱 갤러리 8슬롯 + 패시브 인컴** — 깨어 있는 다락방에서 15초(900프레임)마다 다운로드·코인 적립, `수령!`(START/수령 버튼) · `업데이트!`(20c부터 +12c씩) · 방 화면 `수익!` 배지
- **주인 이름** — `권팝`/`권은우`/`대표님`/`주인님` 프리셋 + 미니 키보드(A–Z/0–9/완료), v1/v2 세이브 마이그레이션 시 **`앗... 당신은 이름이 뭐였죠?`** 한 번 질문
- **쇼츠 후기 10종** — `방금 420 고양이 봄!` … `DSi 팁 쇼츠 꿀잼!` (연속 중복 없음), 도감에 `쇼츠 N회 · 최근: …` 기록
- **떠다니는 `GIFT!` 이벤트** — 선물 상자 / 황금 `420` 코인, `□`(또는 `X`)로 터뜨리기

### PSP에서 달라진 점

1. **와이드스크린 480×272 합성기** (`source/psp_compositor.h`)
   - 위/아래 256×192 화면을 59/64(2×2 박스 필터)로 줄여 좌우에 나란히 배치
   - 민트/골드 헤더(코인·레벨·단계·소리·현재 팝업/미니게임/`STATS 1/4`·`OWNER NAME`·`CLAIM +N` 배지)와 **상황별 PSP 버튼 범례**가 있는 푸터
   - PSP 8888 VRAM 레이아웃 `0xAABBGGRR` (메모리 바이트 순서 R,G,B,A) — 채널 스왑 없음
2. **터치스크린 → 버튼 조작** (`source/main_psp.c` + `source/game.c` 의 `#ifdef TREVOR_PSP_PORT` 블록)
   - NDS의 터치 버튼·탭 UI를 D-pad / X / O / □ / △ / L / R / START / SELECT 로 100% 대체
   - 터치 전용이던 기능에 PSP 버튼을 추가했습니다 (`TREVOR_PSP_PORT` 가드 — DS 빌드 동작은 v1.4.0 그대로):
     - `STATS` **상태/업적/도감** 페이지: `△`(TRIANGLE) = 수동 SAVE, `□`(SQUARE) = RESET EGG(두 번 확인), `↑`/`↓` = 날씨 미리보기 순환, `←`/`→` = 4탭 전환
     - `STATS` **앱** 페이지: `↑`/`↓` 앱 선택, `X` 업데이트!, `START` 수령!, `△` 주인 이름 메뉴, `←`/`→` 탭 전환
     - 방에서 미수령 수익이 있으면 `START` 가 곧바로 `앱` 탭으로 이동, 방 헤더에 `CLAIM +N` 배지
3. **소프트웨어 PSG 사운드** (`source/psp_audio.h`)
   - NDS PSG 하드웨어 대신 `sceAudio` 저우선순위 스레드에서 44.1 kHz 스테레오 16비트 PCM 생성
   - DS판 `handle_sfx()`의 **31개 효과음 + 7개 징글**(이동·클릭·밥·쓰담·청소·잠·기상·부화·진화·레벨업·코인·점프·구매·저장·선물·카드 뒤집기·매치·리듬 판정·가위바위보 승패·날씨·업적·420 피버 등)을 음 하나까지 동일하게 재현
   - `SELECT` 로 음소거 (즉시 모든 목소리 정지)
4. **메모리스틱 세이브 / 로드** — `trevor_pet.sav` (`TRVP` v3, 336바이트 + CRC32)
   - `EBOOT.PBP` 와 같은 폴더(`ms0:/PSP/GAME/TREVOR_PET_PSP/trevor_pet.sav`)에 저장 · PPSSPP에서는 그 폴더의 `memstick/PSP/GAME/TREVOR_PET_PSP/trevor_pet.sav`
   - DS v1.4.0과 **바이트 단위로 같은 little-endian `TRVP` 형식** — v1(126B)·v2(192B)·v3(336B) 모두 읽고 자동 마이그레이션, 저장은 항상 v3(336B) (DSi ↔ PSP/PPSSPP 크로스 세이브!)
   - 저장 시점: 부화·진화·미니게임 결과·SHOP 구매/착용/간식·잠자기/기상·`RESET EGG`·`△` 수동 SAVE·앱 수령/업데이트·제품 출시·주인 이름 확정·변경 시 30초 주기 자동 저장·**HOME 종료 시 마지막 저장**
   - 임시 파일(`trevor_pet.tmp`)에 쓴 뒤 `rename` 교체(실패 시 직접 쓰기 폴백), 로드 시 매직·버전·크기·CRC·모든 수치 범위 검증
5. **XMB 아트워크** — `ICON0.PNG` (144×80, 산타 모자 트래버 + 금색 `TREVOR PET` 배지) · `PIC1.PNG` (480×272 v1.4.0 타이틀)

---

## 조작 (PSP)

| 상황 | PSP 버튼 |
| --- | --- |
| 타이틀 | `X` / `START` 로 시작 (세이브가 있으면 `CONTINUE`) |
| 방 — 버튼 고르기 | `← → ↑ ↓` (또는 아날로그 스틱) 이동 · `X` 실행 |
| SHOP 열기 | **`L` / `R`** (STATS 안에서도 `L`/`R`) |
| SHOP 안 | `← → ↑ ↓` 카드 이동 · `X` 구매/착용/배치 · `L`/`R` 탭 전환 · **`□`/`△` 꾸미기 2쪽 페이지** · `O` 닫기 |
| STATS 4탭 | `START` 열기 · **`←`/`→` 상태/업적/도감/앱 전환** · `O` 닫기 (상태/업적/도감에서는 `X`/`START`도 닫기) |
| STATS 상태/업적/도감 | **`△` 수동 SAVE** · **`□` RESET EGG (두 번)** · `↑`/`↓` 날씨 미리보기 · `L`/`R` SHOP |
| STATS 앱 (갤러리) | `↑`/`↓` 앱 선택 · **`X` 업데이트!** · **`START` 수령!** · **`△` 주인 이름 메뉴** · `O` 닫기 |
| PLAY 미니게임 고르기 | `PLAY` 선택 후 `X` → `← → ↑ ↓` 로 5종 카드 선택 · `X` 시작 · `O` 취소 |
| `캐치!` | `←` `→` 를 누르고 있기 · 아날로그 스틱 좌우 · `O` 그만두기 |
| `점프!` | `X` 또는 `↑` (공중에서 한 번 더 = 2단 점프) · `□`도 점프 · `O` 그만두기 |
| `기억력!` | `← → ↑ ↓` 카드 이동 · `X`/`START`/`□` 카드 뒤집기 · `O` 그만두기 |
| `리듬 탭!` | `X` / `↑` / `□` 탭 (박자에 맞춰) · `O` 그만두기 |
| `가위바위보!` | `←`/`→` 손 고르기 · `X`/`START` 확정 · `O` 그만두기 |
| 미니게임 결과 | `X` 다시 하기(AGAIN) · `O` 그만두기(DONE) |
| 이름 짓기 메뉴 (완성품/주인) | `← → ↑ ↓` 이동 · **`X` 입력** · **`□` 지우기(백스페이스)** · **`START` 완료** · `O` 닫기 |
| 떠다니는 `GIFT!` | **`□`** (또는 `X`) 로 빠르게 터뜨리기 |
| 음소거 | `SELECT` |
| 종료 | `HOME` — 남은 진행을 세이브한 뒤 XMB로 안전하게 복귀 |

NDS판 화면 안의 `A`/`B`/`X`/`Y` 글자는 PSP에서는 `X`(A) / `O`(B) / `□`(X) / `△`(Y) 에 해당합니다.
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

`.github/workflows/build.yml` 이 `trevor-pet` 브랜치와 `v*` 태그에서 실행됩니다.

- `ubuntu-latest` 에서 `docker run --rm -v "$GITHUB_WORKSPACE:/work" -w /work pspdev/pspdev:latest sh -c "make"` 로 빌드 (`-DTREVOR_PSP_PORT` 포함)
- **`EBOOT.PBP`** 와 `.sha256` 를 아티팩트 `trevor-pet-psp-eboot` 로 업로드
- **`v*` 태그**를 푸시하면 GitHub Release를 만들고 `EBOOT.PBP` 첨부 (기존 PSP 태그 규칙: `v1.0.0-derby`, `v1.1.0-trevor` → 이번엔 `v1.4.0-trevor`)

```bash
# 새 버전 릴리스
git tag v1.4.0-trevor
git push origin v1.4.0-trevor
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
`PSP_EBOOT_TITLE=TREVOR PET PSP`, `LIBS=-lpspaudio`, `-std=gnu17 -O2 -Wall -Wextra -DTREVOR_PSP_PORT`).

---

## 호스트 미리보기 · 검증

ROM과 **같은** `source/game.c` · `source/gfx.c` · `source/font_kr.h` · `source/psp_compositor.h` 를 PC에서 컴파일합니다 (Zig, GCC, Clang 아무거나).

```bash
mkdir -p shots build
zig cc -O2 -std=c99 -Wall -Wextra -Werror -DTREVOR_PSP_PORT \
        -o build/psp_preview tools/psp_preview.c source/game.c source/gfx.c
./build/psp_preview shots shots     # 480x272 PPM + 채널/프레임 셀프테스트
./build/psp_preview checks          # PSP 패드로 전 기능 체크
./build/psp_preview fuzz 30000      # 랜덤 PSP 패드 퍼즈 + 불변식 검사
python3 tools/ppm2png.py shots      # shots/*.ppm -> shots/*.png (1:1, Pillow)
python3 tools/make_icons.py shots . # ICON0.PNG / PIC1.PNG + docs/screenshots
python3 tools/check_kr_font.py      # 한글 UI 문자열 100% 조합형 커버리지 (두부 0개)
```

### DSi ↔ PSP/PPSSPP 크로스 세이브 검증

```bash
ZIG=/path/to/zig tools/cross_save_test.sh
```

- DS v1.4.0 코어(`../trevor-pet-ds/source`)와 PSP v1.4.0 코어로 각각 `tools/cross_save_tool.c` 를 컴파일해
  **같은 리치 상태(우주 트래버, 레벨 16, 코인 913, 가구 0x3F, 코스튬, 앱 8슬롯, 쇼츠 27회, 주인 이름 `권은우`)** 의 v3 세이브를 생성 → SHA-256 / 필드 덤프 / 재저장 바이트가 전부 동일
- **PSP v3 → DS 로더**, **DS v3 → PSP 로더** 왕복 + 재저장 바이트 `cmp` 일치
- 실제 **DS v1.1.0(126B v1)·DS v1.3.0(192B v2)** 소스를 git 히스토리에서 꺼내 만든 정품 레거시 세이브를 PSP 로더가 v3로 자동 마이그레이션 → DS와 똑같이 읽음
- **`source/main_psp.c` 원본의 `save_read_file()`/`save_write_file()`** 를 호스트 PSP 스텁으로 직접 실행해 DS v3/ v1/ v2 세이브를 읽고(필드 100% 일치, `권은우님, 어서 와!` 인사) v3 336B로 되쓰기 → DS 코어가 CONTINUE + 1룸 프레임 후 저장한 바이트와 **완전히 동일**

### 실제 `source/main_psp.c` 를 PC에서 실행하는 "가짜 PSP" 테스트

`tools/psp_stub/` 은 PSPSDK 헤더를 대신하는 작은 호스트 스텁으로, **`main_psp.c` 원본을 그대로**
컴파일·실행해서 디스플레이 모드·VRAM 더블버퍼·컨트롤러 스크립트·오디오 스레드·HOME 종료 콜백·
**실제 파일 I/O(`trevor_pet.sav`, TRVP v3 336B)** 까지 검증합니다.

```bash
zig cc -std=gnu17 -O2 -Wall -Wextra -Werror -DPSP_HOST_TEST -DTREVOR_PSP_PORT -Dmain=psp_main \
        -I tools/psp_stub -c source/main_psp.c -o build/main_psp_host.o
zig cc -std=gnu17 -O2 -Wall -Wextra -Werror -DTREVOR_PSP_PORT -I tools/psp_stub \
        tools/psp_stub/psp_runtime.c build/main_psp_host.o source/game.c source/gfx.c \
        -o build/psp_host_test -lpthread
mkdir -p build/host && cd build/host && ../psp_host_test .
# -> HOST RUN RESULT: ALL CHECKS PASSED (trevor_pet.sav 336 B, TRVP v3 생성 확인)
# 같은 폴더에서 한 번 더 실행하면 저장된 트래버로 CONTINUE 로드 확인
```

### 검증 결과 (이 저장소에서 실제로 실행)

- **호스트 컴파일**: `game.c` · `gfx.c` · `psp_preview.c` · `main_psp.c` 모두 `-std=c99 -O2 -Wall -Wextra -Werror` 경고 0 (`main_psp.c` 는 `-std=gnu17`)
- **채널 셀프테스트**: `PSP_RGB(255,0,0) == 0xFF0000FF` (메모리 바이트 `FF 00 00 FF`), `PSP_RGB(0,0,255) == 0xFFFF0000` — R/B 스왑 없음
- **프레임 셀프테스트**: 금색 구분선(44행)이 `RGB(255,206,64)` 로 정확히 출력
- **조합형 한글 체크**: 11,172자 전부 10×10 글리프 생성, `check_kr_font.py` — UI 문자열 2,078 코드포인트 / 330개 한글 음절 전부 커버 (두부 0개)
- **PSP 패드 체크 (`./build/psp_preview checks`)**: 타이틀→알 부화, 미니게임 5종 전부 PSP 패드로 카운트다운→플레이→결과까지 완주, STATS 4탭 `←/→`, 날씨 `↑/↓` 순환, `△` 수동 SAVE→SAVED!, `□` RESET 두 번, `START` 수령!/업데이트!, `△` 주인 이름 메뉴→`권은우` 확정, 이름 메뉴 `TR42` 입력/□ 지우기/START 출시!, SHOP 4탭·꾸미기 2쪽(□/△)·가구 구매/배치, 쇼츠 후기, 숨은 진화, v3 라운드트립·CRC·v2/v1 마이그레이션·주인 이름 프롬프트(`앗... 당신은 이름이 뭐였죠?`), `□` RESET 전체 삭제 — **전부 통과**
- **퍼즈**: `./build/psp_preview fuzz 30000` → 30,000프레임 · 310회 합성렌더 · 불변식 위반 0
- **크로스 세이브**: DS↔PSP v3 파일 SHA-256 동일(`8cfe59c8…`), 필드 덤프 동일, 재저장 바이트 동일, DS v1.1.0 v1(126B)·DS v1.3.0 v2(192B) → PSP v3 마이그레이션 후 DS와 뷰 동일, `main_psp.c` 실제 로더/라이터 왕복 일치 — `CROSS-SAVE TEST: ALL CHECKS PASSED`
- **main_psp.c 가짜 PSP 실행**: `sceDisplaySetMode(480,272)`, SetFrameBuf 2812회 모두 정상 인자(더블버퍼·stride 512·8888), HOME 종료 콜백 → `sceKernelExitGame()`, 오디오 채널 예약/해제, PCM 피크 21504(비클리핑), **실제 `trevor_pet.sav` 336바이트 `TRVP` v3 파일 생성** + **재실행 시 CONTINUE 로드** — `ALL CHECKS PASSED`
- **화면 검수**: `shots/` 의 62장 480×272 PNG를 직접 열어 타이틀·방+가구+날씨·앱 갤러리·코딩/완성품/이름 메뉴·주인 이름 프롬프트·쇼츠 후기 등 글자 선명도·겹침 없음·색상 정확도 확인
- **아직 검증하지 못한 것**: **실제 PSP 실기기** 및 **PPSSPP** 에서의 실행은 이 환경에서 확인하지 못했습니다 (호스트 스텁 검증까지 완료). GitHub Actions의 pspdev `EBOOT.PBP` 빌드와 태그 릴리스는 아래 릴리스에서 확인합니다.

---

## 프로젝트 구조

```
source/
  main_psp.c        PSP 플랫폼 레이어: 480×272 8888 VRAM 더블버퍼, 컨트롤러 매핑, sceAudio 스레드,
                    메모리스틱 세이브(trevor_pet.sav TRVP v1/v2/v3 읽기 · v3 쓰기 · 자동 저장), HOME 종료 콜백, RNG 시드
  psp_compositor.h  480×272 와이드스크린 합성기 (헤더/푸터/4탭·미니게임·이름 메뉴 범례/59/64 박스 필터)
  psp_audio.h       소프트웨어 PSG 신스 (31개 SFX + 7개 징글, 44.1 kHz 스테레오 PCM)
  game.h/.c         TREVOR PET DS v1.4.0 게임 상태·로직·두 화면 렌더러 (PSP 전용 #ifdef TREVOR_PSP_PORT 블록만 추가)
  gfx.h/.c          256×192 소프트웨어 렌더러 + 조합형 한글 엔진 (DS판과 바이트 단위 동일)
  font_kr.h         조합형 한글 11,172자 초/중/종성 마스크 (DS판과 바이트 단위 동일)
  font.h            5×7 ASCII 비트맵 폰트 (동일)
  sprites.h         오니기리·비구름·벌레·스피커 ASCII 스프라이트 (동일)
tools/
  psp_preview.c     PC용 480×272 스크린샷 하네스 + checks/fuzz
  check_kr_font.py  한글 UI 문자열 조합형 커버리지 체크
  cross_save_tool.c DSi↔PSP 세이브 생성/덤프/재저장/진행 도구
  save_io_test.c    실제 main_psp.c save_read_file()/save_write_file() 호스트 검증
  legacy_gen.c      DS v1.1.0/v1.3.0 정품 레거시 세이브 생성기
  cross_save_test.sh 크로스 세이브 전체 자동 검증 스크립트
  ppm2png.py        PPM → 1:1 PNG 변환 (Pillow)
  make_icons.py     ICON0.PNG (144×80) · PIC1.PNG (480×272) · docs/screenshots 생성
  psp_stub/         main_psp.c 를 PC에서 실행하는 가짜 PSP 런타임 (PSPSDK 헤더 스텁)
ICON0.PNG           PSP XMB 아이콘 (144×80, 산타 모자 트래버 + TREVOR PET 배지)
PIC1.PNG            PSP XMB 배경 (480×272 v1.4.0 타이틀)
shots/              미리보기 480×272 PNG/PPM 스크린샷
docs/screenshots/   README용 스크린샷 40장
ci/build.yml        GitHub Actions 워크플로 사본 (pspdev/pspdev Docker, EBOOT.PBP 아티팩트/릴리스)
Makefile            PSPSDK 표준 Makefile (TARGET := trevor-pet-psp, BUILD_PRX = 1, -DTREVOR_PSP_PORT)
```

## 라이선스 · 크레딧

- 게임 코드: cheolgwongwon-crypto (`@cheolgwongwon-crypto`) — TREVOR PET DS v1.4.0 Korean Edition 포팅
- PSP 포트: 같은 `game.c` / `gfx.c` 를 공유하는 `DERBY PSP` 아키텍처 재사용
- 빌드: [pspdev](https://github.com/pspdev) PSPSDK (pspdev/pspdev Docker 이미지, zlib license)
- 🌱 `420` — 깜짝 이스터에그 💚
