# 🌌 ESP8266 MAX7219 LED Animation System

![Status](https://img.shields.io/badge/Status-Completed-success)
![Platform](https://img.shields.io/badge/Platform-ESP8266-blue)
![Display](https://img.shields.io/badge/Display-MAX7219%20%7C%20SSD1306-orange)

ESP8266(NodeMCU v2)을 활용한 **32x8 LED 매트릭스 애니메이션 시스템**입니다. 30가지의 고퀄리티 애니메이션을 구현하며, OLED 디스플레이를 통해 실시간 상태 대시보드를 제공합니다.

---

## 📺 Preview & Simulation
개발 단계에서 하드웨어 없이 로직을 확인할 수 있는 웹 시뮬레이터가 포함되어 있습니다.
- **[Web Simulator (index.html)](./index.html)**: 브라우저에서 애니메이션과 OLED 레이아웃을 즉시 확인 가능합니다.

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

### 2. Power Requirements
- **VCC**: 5V (Vin 핀 권장). 4개의 패널이 모두 점등될 경우 약 1A 이상의 전류가 필요하므로 외부 전원 공급을 권장합니다.
- **GND**: ESP8266과 매트릭스의 Ground를 반드시 공유해야 합니다.

---

## 💻 Developer Guide

### 1. Software Logic Flow
- **Main Loop**: 100ms 주기로 애니메이션 프레임을 업데이트하며, 동시에 OLED의 ProgressBar와 시간을 갱신합니다.
- **Animation Module**: `aniMatrixRain()`, `aniHeartPulse()` 등 각 효과가 독립된 함수로 분리되어 있어 커스텀 효과 추가가 용이합니다.
- **OLED System**: 한글 폰트 미지원 문제를 해결하기 위해 내부 로직에서는 한글 제목을 관리하되, OLED 출력 시에는 정합된 영문 제목(`modeNamesEng`)을 매칭하여 출력합니다.

### 2. Dependency Libraries
- `MD_MAX72XX` (v3.5.1+)
- `ESP8266 and ESP32 OLED driver for SSD1306 displays` (v4.6.2+)

### 3. Build & Deployment (CLI Example)
```bash
# 최신 소스코드 폴더로 이동
cd ESO8266_MAX7219_30ANI

# 컴파일 및 업로드 (포트 번호는 환경에 맞게 수정)
arduino-cli compile --fqbn esp8266:esp8266:nodemcuv2 .
arduino-cli upload -p /dev/cu.usbserial-10 --fqbn esp8266:esp8266:nodemcuv2 .
```

---

## 🔍 Troubleshooting: HW Detector
중국산 MAX7219 모듈의 경우 제조사마다 하드웨어 타입(`FC16`, `GENERIC`, `ICSTATION` 등)이 달라 화면이 뒤집히거나 전체 점등되는 현상이 발생할 수 있습니다.
- **[`HW_Detector/`](./HW_Detector/)**: 저장소에 포함된 이 유틸리티를 업로드하면 10초마다 하드웨어 타입을 자동으로 순환하며 OLED에 현재 적용된 타입 이름을 표시합니다. 정상적으로 보이는 타이밍의 이름을 소스코드의 `#define HARDWARE_TYPE`에 적용하세요.

---

## 🎨 Animation Master List
시스템은 10초 주기로 아래의 30가지 모드를 순환합니다.

| ID | Title (KR/EN) | Description |
| :--- | :--- | :--- |
| 01 | 매트릭스 레인 / Matrix Rain | 영화 매트릭스 스타일의 디지털 드랍 |
| 04 | 두근거리는 하트 / Heart Pulse | 4개 패널에서 동시 박동하는 하트 효과 |
| 09 | DNA 나선 / DNA Helix | 유기적인 사인파 결합 애니메이션 |
| 17 | 테트리스 / Tetris | 랜덤 블록 낙하 시뮬레이션 |
| 24 | 팩맨 / Pacman | 도트를 먹으며 지나가는 Pacman 캐릭터 |
| ... | *외 총 30종 구현 완료* | 상세 코드는 .ino 파일 참조 |

---

## 📂 Project Structure
```text
.
├── ESO8266_MAX7219_30ANI/  # 메인 소스코드 (30 ANI)
├── HW_Detector/            # 하드웨어 타입 자동 감지 유틸리티
├── index.html              # 웹 기반 애니메이션 시뮬레이터
├── README.md               # 개발자 문서
└── .gitignore              # Git 관리 예외 설정
```

---

## 📝 License & Contribution
- 이 프로젝트는 오픈소스 미디어 아트 프로젝트입니다.
- **Git**을 통해 버전 관리가 이루어지고 있으며, 새로운 애니메이션 추가 시 Pull Request를 환영합니다.
- 작성자: Antigravity AI
