# 🌌 ESP8266 MAX7219 LED Animation System (v2.0)

![Main View](./screenshot1.png)

![Status](https://img.shields.io/badge/Status-Completed-success)
![Platform](https://img.shields.io/badge/Platform-ESP8266-blue)
![Display](https://img.shields.io/badge/Display-MAX7219%20%7C%20SSD1306-orange)
![Interface](https://img.shields.io/badge/UI-Web%20Control%20Panel-green)

ESP8266(NodeMCU v2)을 활용한 **32x8 LED 매트릭스 애니메이션 통합 시스템**입니다. 30가지의 고퀄리티 애니메이션을 구현하며, 기기 자체에서 호스팅하는 **웹 제어판(Web Control Panel)**을 통해 실시간 설정 및 하드웨어 교정이 가능합니다.

---

## 🚀 Key Features

- **30 High-Quality Animations**: 매트릭스 레인, 팩맨, 테트리스 등 30종의 역동적인 효과.
- **Web Control Panel**: 브라우저를 통해 밝기, 속도(FPS), 재생 모드, 애니메이션을 실시간 제어.
- **Dynamic Panel Calibration**: 드래그 앤 드롭 웹 UI로 잘못 연결된 패널 순서를 코드 수정 없이 실시간 교정.
- **Dual Display Dashboard**: OLED(SSD1306)를 통한 시스템 상태(IP, RSSI, 재생 프로그레스) 모니터링.
- **Real-time Canvas Preview**: 웹 제어판에서 현재 LED에 출력되는 화면을 동일하게 미리보기.

---

## 🛠 Hardware Architecture

### 1. Pin Mapping
| Function | ESP8266 (NodeMCU) | Description |
| :--- | :--- | :--- |
| **MAX7219 DIN** | `D7` (GPIO13) | LED 매트릭스 데이터 입력 |
| **MAX7219 CLK** | `D4` (GPIO2) | LED 매트릭스 클럭 |
| **MAX7219 CS** | `D8` (GPIO15) | LED 매트릭스 칩 셀렉트 |
| **OLED SDA** | `D5` (GPIO14) | I2C 데이터 |
| **OLED SCL** | `D6` (GPIO12) | I2C 클럭 |

### 2. Physical Layout
- **LED Matrix**: 8x8 패널 4개가 결합된 32x8 구조 (`FC16_HW` 또는 `ICSTATION_HW` 등 지원).
- **OLED**: 128x64 해상도의 SSD1306 I2C 모듈.

---

## 🌐 Web Control Panel
ESP8266이 할당받은 IP 주소로 접속하면 강력한 웹 제어판을 사용할 수 있습니다.

![Control Panel](./screenshot2.png)

- **재생 제어**: 전체 자동 재생, 단일 모드 반복, 특정 애니메이션 즉시 재생.
- **파라미터 튜닝**: LED 밝기(0-15), 재생 속도(1-30 FPS), 모드 전환 대기 시간(3-60초).
- **패널 실시간 교정(클릭 2번 교체)**: 패널 연결이 물리적으로 뒤섞였을 때 직관적으로 타일을 클릭-클릭하여 자리를 변경. 
- **개별 패널 반전(Flip)**: 각 LED 패널 타일에 있는 `⇄` 버튼으로 특정 패널만 수평 반전(가로 뒤집기) 적용.
- **원클릭 코드 자동 복사**: 브라우저 권한에 상관없이 강제(Hidden Textarea 방식)로 완벽하게 2차원 배열 C++ 코드 복사.
- **직관적 번호 식별**: `번호 표시` 버튼 클릭 시 LED는 물론 웹 UI 타일 정중앙에도 물리적 P1~P4 번호가 5초간 강조 렌더링.
- **모던 UI**: 모든 이모지를 세련된 벡터형 `Lucide` 아이콘으로 전면 교체.

---

## 🔌 API Documentation (REST)
다른 시스템(Home Assistant 등)과 연동할 수 있는 간단한 API를 제공합니다.

| Endpoint | Method | Params | Description |
| :--- | :--- | :--- | :--- |
| `/api/status` | GET | - | 현재 모드, 밝기, 네트워크 등 전반적인 상태 반환 (JSON) |
| `/api/play` | GET | `mode=0~29` | 특정 애니메이션 번호로 즉시 변경 |
| `/api/brightness`| GET | `v=0~15` | LED 밝기 조절 |
| `/api/fps` | GET | `v=1~30` | 애니메이션 재생 속도 조절 |
| `/api/duration` | GET | `v=초` | 자동 재생 시 모드 유지 시간 설정 |
| `/api/autoplay` | GET | `v=0/1` | 자동 재생 켜기/끄기 |
| `/api/shownum` | GET | - | 5초간 패널 번호 식별 모드 실행 |

---

## 🎨 Animation Master List
시스템은 설정된 주기로 아래의 30가지 모드를 순환합니다.

| ID | Title (KR/EN) | Description |
| :--- | :--- | :--- |
| 01 | 매트릭스 레인 / Matrix Rain | 영화 매트릭스 스타일의 디지털 드랍 |
| 02 | 불꽃놀이 / Firework | 밤하늘에 터지는 불꽃 파티클 효과 |
| 03 | 회오리 바람 / Spiral | 중심에서 바깥으로 뻗어나가는 나선 |
| 04 | 두근거리는 하트 / Heart Pulse | 속이 빈 하트와 꽉 찬 하트가 번갈아 채워지는 박동 효과 |
| 05 | 통통 튀는 공 / Bouncing Ball | 모서리를 튕기며 이동하는 점프 볼 |
| 06 | 밤하늘의 별 / Starfield | 왼쪽으로 이동하는 다이나믹 우주 배경 |
| 07 | 물결치는 파도 / Wave | 부드럽게 흐르는 사인 곡선 파도 |
| 08 | 전격 Z작전 / Knight Rider | 좌우를 왕복하는 스캐너 바 |
| 09 | DNA 나선 / DNA Helix | 두 개의 사인파가 교차하는 입체 나선 |
| 10 | 소나기 / Rain | 위에서 아래로 떨어지는 비 효과 |
| 11 | 기어가는 뱀 / Snake | 패널 전체를 자유롭게 누비는 스네이크 |
| 12 | 커지는 사각형 / Expanding Box | 중심에서 팽창하는 동심 사각형 |
| 13 | 랜덤 채우기 / Random Fill | 무작위로 픽셀이 켜지고 지워지는 노이즈 |
| 14 | 레이더 스캔 / Radar Scan | 360도로 회전하는 레이더 스캐너 선 |
| 15 | 시계 바늘 / Clock Sweep | 중심축을 기준으로 회전하는 시계 바늘 |
| 16 | 지그재그 / Zig Zag | 지그재그로 패널을 채워나가는 스네이크 선 |
| 17 | 테트리스 블록 / Tetris | 랜덤하게 떨어지며 쌓이는 테트리스 조각 |
| 18 | 로딩 바 / Loading Bar | 좌에서 우로 차오르는 시스템 프로그레스 바 |
| 19 | 심박수 그래프 / Heartbeat | 심전도 모니터처럼 통통 튀는 펄스 그래프 |
| 20 | 회전하는 막대 / Rotating Bar | 각 패널 중심에서 회전하는 스피너 막대 |
| 21 | 랜덤 노이즈 / Noise | 고주파수 TV 노이즈 화면 효과 |
| 22 | 커튼 열기 / Curtain | 중앙에서 바깥으로 갈라지며 열리는 커튼 |
| 23 | 워프 드라이브 / Warp Drive | 광속으로 우주를 돌파하는 하이퍼 드라이브 |
| 24 | 팩맨 / Pacman | 도트를 먹으며 좌우로 지나가는 팩맨 캐릭터 |
| 25 | 자라나는 나무 / Growing Tree | 바닥에서 위로 뻗으며 자라는 디지털 트리 |
| 26 | 모래시계 / Sand Fall | 바닥부터 모래가 떨어지며 쌓이는 샌드박스 |
| 27 | 사선 이동 / Diagonal Move | 화면을 꽉 채우며 흐르는 대각선 패턴 |
| 28 | 십자 이동 / Cross Move | 교차하는 가로/세로 선의 이동 타겟팅 |
| 29 | 원형 파동 / Ripple | 중앙에서 물결처럼 퍼지는 링 동심원 |
| 30 | 마지막 축제 / Sparkle | 모든 픽셀이 무작위로 반짝이는 스파클 파티 |

---

## 💻 Developer Guide

### 1. Dependency Libraries
다음 라이브러리를 아두이노 라이브러리 매니저에서 설치해야 합니다.
- `MD_MAX72XX` (v3.5.1+)
- `ESP8266 and ESP32 OLED driver for SSD1306 displays` (v4.6.2+)

### 2. Build & Deployment
```bash
# 최신 소스코드 폴더로 이동
cd ESO8266_MAX7219_30ANI

# 컴파일 및 업로드
arduino-cli compile --fqbn esp8266:esp8266:nodemcuv2 .
arduino-cli upload -p [YOUR_PORT] --fqbn esp8266:esp8266:nodemcuv2 .
```

---

## 📂 Project Structure
```text
.
├── ESO8266_MAX7219_30ANI/  # 메인 펌웨어 소스코드 (30 ANI + Web Control)
├── HW_Detector/            # 하드웨어 타입 자동 감지 유틸리티
├── index.html              # 웹 제어판 독립형 UI (시뮬레이터 기능 포함)
├── README.md               # 프로젝트 상세 문서
└── .gitignore              # Git 배제 파일 설정
```

---

## 📝 License & Contribution
- 이 프로젝트는 오픈소스 미디어 아트 프로젝트입니다.
- **Antigravity AI**에 의해 분석 및 문서화되었습니다.
- 버그 리포트나 새로운 애니메이션 알고리즘 기여를 환영합니다.
