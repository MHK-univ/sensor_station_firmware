# CAP_SensorStation

Edge AI 기반 환경 센서 스테이션 및 실시간 모니터링 플랫폼 — ESP32-S3 펌웨어

> 영남대학교 캡스톤 디자인 | 상태: 개발 중 (v0.1.1-dev)

## 개요

공기질에 따라 꽃봉오리가 열리고 닫히며 LED·LCD로 상태를 알려 주는 "환기알리미" 센서 스테이션입니다.

## 주요 기능

- [x] 센서 4종 측정 및 통합 측정 루프 (I2C / UART)
- [x] 통합 회로 설계 (Overall.SchDoc)
- [x] 웹 대시보드 (SoftAP 접속, 센서값·배터리 잔량 표시)
- [x] CO₂ 연동 꽃(서보) 개폐 + RGB LED 표시
- [x] 배터리 전원 (정전 대비) 및 잔량 측정
- [ ] LCD 표시 (ILI9341, 현재 단색 채우기만 구현)
- [ ] 무선 데이터 전송 (모니터링 플랫폼 연동)
- [ ] 엣지 AI 추론
- [ ] OTA 펌웨어 업데이트

## 하드웨어 구성

| 구분 | 부품 | 측정 항목 | 통신 |
|---|---|---|---|
| MCU | LOLIN S3 Pro (ESP32-S3) | - | - |
| 온습도/기압 | GY-BME280-5V | 온도, 습도, 기압 | I2C (0x76) |
| 미세먼지 | PM2009 | PM1.0 / PM2.5 / PM10 | I2C (0x28) |
| CO₂ | CM1107 | CO₂ (NDIR) | I2C (0x31) |
| 포름알데히드 | CB-HCHO-V4S | HCHO | UART |
| 전원 | LiPo 3.7V (JST-PH 2.0) + DC-DC 5V 승압 | - | - |
| 액추에이터 | SG90 서보 (꽃 개폐), RGB LED 모듈 | - | PWM / GPIO |
| 디스플레이 | ILI9341 2.4" TFT (터치 미사용) | - | SPI |

### 핀 연결

| 신호 | ESP32-S3 | 연결 대상 |
|---|---|---|
| I2C SDA / SCL | GPIO9 / GPIO10 | BME280, PM2009, CM1107 (공용 버스, 4.7kΩ 풀업 → 3.3V) |
| UART TX / RX | GPIO43 / GPIO44 | CB-HCHO RXD / TXD |
| 서보 신호 | GPIO4 | SG90 (닫힘 19° / 열림 80°) |
| RGB LED | GPIO5 / 6 / 7 | R / G / B |
| 배터리 전압 | GPIO3 (ADC1_CH2) | 분압 1/2 |
| LCD SPI | MOSI 11, SCLK 12, CS 48, DC 47, RST 21, BL 14 | ILI9341 |

### 전원 구성

```
LiPo 3.7V ──► LOLIN S3 Pro (BT+/BT-) ──VIN──► DC-DC 5V 승압 ──► PM2009, CM1107, CB-HCHO (5V)
                                        └──────────────────────► BME280 (VIN)
```

- PM2009, CM1107은 5V ±0.1V가 필요하여 승압 컨버터를 사용합니다.

## 개발 환경

- ESP-IDF v6.1
- Visual Studio Code + ESP-IDF 확장
- Target: `esp32s3`

## 빌드 및 업로드

```bash
git clone -b dev https://github.com/MHK-univ/sensor_station_firmware.git
cd sensor_station_firmware
idf.py set-target esp32s3
idf.py build
idf.py -p COMx flash monitor
```

`COMx`는 본인 PC의 포트 번호로 변경하세요. (VS Code: 하단 상태바의 포트/플래시 버튼 사용 가능)

## 폴더 구조

```
sensor_station_firmware/
├─ main/                 # app_main (초기화 호출만)
├─ components/
│  ├─ board_config/      # 핀·배선 상수
│  ├─ bme280, cm1107, pm2009, cb_hcho, battery/   # 센서 드라이버
│  ├─ sensor_hub/        # I2C 버스 + 측정 태스크 + 값 공유
│  ├─ servo_flower/      # 꽃(서보) 제어
│  ├─ status_led/        # RGB LED
│  ├─ display_ili9341/   # LCD
│  ├─ env_control/       # CO2 → LED·꽃·LCD 제어
│  ├─ wifi_manager/      # SoftAP
│  └─ web_server/        # 대시보드, /data JSON
├─ docs/                 # 데이터시트, 회로도 PDF
├─ hardware/             # Altium 회로도/PCB
├─ archive/              # 센서별 단독 테스트 코드 (보관용)
├─ sdkconfig.defaults
└─ partitions.csv
```

## 개발 규칙

- 브랜치: `main`(안정) / `dev`(개발)
- 커밋 접두사: `feat:` `fix:` `docs:` `refactor:`
- 릴리스: 태그(`v0.x.0`) + GitHub Releases에 `.bin` 첨부

## 로드맵

1. 센서 4종 통합 측정 및 로그 출력
2. 배터리·5V 승압 전원 검증
3. 엣지 AI API 선정 및 적용
4. 데이터 전송 및 모니터링 플랫폼 연동
5. OTA 업데이트
6. PCB 제작 및 패키징

## 팀

4팀 — 영남대학교 (총 4인)

## 라이선스

TBD
