# ESP8266 MAX7219 32x8 LED Matrix & OLED Animation System

이 프로젝트는 **ESP8266 (NodeMCU v2)**를 메인 컨트롤러로 사용하여, **32x8 MAX7219 LED 매트릭스**에 30가지의 화려한 애니메이션을 구현하고, **OLED 디스플레이**를 통해 실시간 상태를 모니터링하는 시스템입니다.

## 🚀 주요 기능
- **30가지 멋진 애니메이션**: 매트릭스 레인, 불꽃놀이, DNA 나선, 테트리스 블록 등 고퀄리티 효과 포함
- **OLED 실시간 모니터링**: 
  - 현재 실행 중인 애니메이션 번호 및 제목 (한국어)
  - 10초 주기 진행 상태 표시 (ProgressBar)
  - 경과 시간 및 전체 주기 시간 표시
- **모듈화된 애니메이션 루프**: 각 애니메이션은 독립된 함수로 구현되어 확장 및 수정이 용이함

## 🛠 하드웨어 구성
### 1. 주요 부품
- **Controller**: ESP8266 NodeMCU v2
- **LED Display**: MAX7219 8x8 Matrix x 4 (Total 32x8)
- **Status Display**: SSD1306 0.96" OLED (I2C)

### 2. 고정 핀 맵 (Pin Mapping)
| 기능 | ESP8266 Pin | 물리 핀 (NodeMCU) | MAX7219 / OLED 핀 |
| :--- | :--- | :--- | :--- |
| **MAX DIN** | D7 | GPIO13 | DIN |
| **MAX CLK** | D4 | GPIO2 | CLK |
| **MAX CS** | D8 | GPIO15 | CS |
| **OLED SDA** | D5 | GPIO14 | SDA |
| **OLED SCL** | D6 | GPIO12 | SCL |
| **POWER** | 3.3V / 5V | - | VCC |
| **GROUND** | GND | - | GND |

## 💻 개발 환경 및 라이브러리
### 1. 필수 라이브러리
다음 라이브러리를 Arduino Library Manager 또는 CLI를 통해 설치해야 합니다.
- `MD_MAX72XX`: LED 매트릭스 제어 핵심 라이브러리
- `ESP8266 and ESP32 OLED driver for SSD1306 displays`: OLED 제어 라이브러리
- `Wire` & `SPI`: 표준 통신 라이브러리

### 2. 빌드 및 업로드 (CLI 기준)
```bash
# 컴파일
arduino-cli compile --fqbn esp8266:esp8266:nodemcuv2 ESO8266_MAX7219_30ANI

# 업로드
arduino-cli upload -p /dev/cu.usbserial-10 --fqbn esp8266:esp8266:nodemcuv2 ESO8266_MAX7219_30ANI
```

## 📂 프로젝트 구조
- `ESO8266_MAX7219_30ANI/`: 메인 소스코드 폴더
  - `ESO8266_MAX7219_30ANI.ino`: 30가지 애니메이션 및 OLED 업데이트 로직
- `.gitignore`: Git 제외 파일 설정 (.DS_Store, build 파일 등)
- `README.md`: 프로젝트 문서 (본 파일)

## 🎨 애니메이션 목록
1. 매트릭스 레인, 2. 불꽃놀이, 3. 회오리 바람, 4. 심장 박동, 5. 통통 튀는 공
6. 별자리 흐름, 7. 물결 파동, 8. 전격 Z작전, 9. DNA 나선, 10. 소나기
11. 스네이크, 12. 확장 상자, 13. 랜덤 채우기, 14. 레이더 스캔, 15. 시계 바늘
... (외 총 30종)

## 📝 라이선스
이 프로젝트는 개인 개발용 미디어 아트 프로젝트로 자유롭게 수정 및 배포가 가능합니다.
