# STM32F4DISCOVERY 포트 (개발 환경 시험용)

집에 있는 STM32F4DISCOVERY(STM32F407VG)로 **빌드 → 업로드 → 디버깅 → Modbus 통신 → 교정** 흐름을 시험하는 포트입니다. 코어(`core/`)와 드라이버는 G0 포트와 같은 코드입니다. 양산 하드웨어와는 관계없고, 이 브랜치(`feature/f407-discovery`)에서만 씁니다.

## 빌드 환경

| 환경 | 센서 | 용도 |
|---|---|---|
| `disco_f407vg` (기본) | **없어도 됨.** 가상 전극(오프셋 +8 mV, 기울기 97 %)과 가상 25.0 ℃ | 보드와 USB-UART 어댑터만으로 시험 |
| `disco_f407vg_hw` | ADS1220(SPI2), SHT40(I2C1) 실물 연결 | 아날로그 보드가 생긴 뒤 |

빌드 확인(2026-12-19): 두 환경 모두 성공, `-Wextra` 경고 0개. 가상 센서 Flash 21 KB, 실물 23 KB. **실기 동작은 아직 확인하지 않았습니다.**

## 준비물
- STM32F4DISCOVERY와 USB 케이블(보드의 ST-LINK USB 포트 쪽, Mini-B)
- **3.3 V USB-UART 어댑터** (CP2102, FT232, CH340 등. 5 V 신호 전용 어댑터는 안 됨)
- 점퍼선 3가닥

## 배선

| Discovery 핀 | 연결 | 비고 |
|---|---|---|
| PA2 (USART2 TX) | 어댑터 **RX** | |
| PA3 (USART2 RX) | 어댑터 **TX** | |
| GND | 어댑터 GND | |
| PA1 | (RS485 트랜시버 DE·RE̅) | 어댑터로 시험할 때는 비워 둠 |

RS485로 시험하려면 PA2→트랜시버 DI, PA3←RO, PA1→DE+RE̅에 연결합니다. 트랜시버는 3.3 V 전원의 THVD1410이나 MAX3485 모듈을 씁니다.

`disco_f407vg_hw`용 추가 배선:

| 기능 | 핀 |
|---|---|
| ADS1220 SCLK / DOUT / DIN / CS / DRDY | PB13 / PB14 / PB15 / PB12 / PB11 |
| SHT40 SCL / SDA | PB6 / PB9 (보드 오디오 DAC와 같은 버스, 보드 풀업 사용) |

SPI1(PA5–7)은 보드 가속도계가, PA9–12는 USB OTG가, PB10·PC3은 마이크가 쓰고 있어서 피했습니다(UM1472 기준). 실물에서 한 번 더 확인해 주세요.

## 업로드

```bash
cd firmware && ~/.platformio/penv/bin/pio run -e disco_f407vg -t upload
```

처음 업로드할 때 PlatformIO가 OpenOCD를 내려받습니다. STM32CubeProgrammer로 `.pio/build/disco_f407vg/firmware.bin`을 0x08000000에 구워도 됩니다.

## LED

| LED | 의미 |
|---|---|
| 초록 (PD12) | 1 Hz 깜빡임 = 메인 루프 동작 중 |
| 주황 (PD13) | Modbus 프레임을 받으면 잠깐 켜짐 |
| 빨강 (PD14) | ADC 또는 하우징 센서 이상 (`_hw` 환경에서 센서 미연결 시) |
| 파랑 (PD15) | 가상 표준액: 꺼짐 = pH 7.00, 켜짐 = 4.01, 빠른 깜빡임 = 10.01 |

**파란 사용자 버튼**을 누르면 가상 표준액이 7.00 → 4.01 → 10.01 → 7.00 순으로 바뀝니다.

## Modbus 시험

통신 기본값은 BOQU와 같은 **주소 2, 9600 bps, 8N1**입니다. `mbpoll`(`brew install mbpoll`)이나 기존 테스터(`new_ec_ph_tester`)의 Raw Modbus 탭을 씁니다. 아래 명령의 포트 이름(`/dev/tty.usbserial-XXXX`)은 `ls /dev/tty.usb*`로 확인합니다. `-0`은 주소를 0부터 센다는 뜻입니다.

**1. 장치 정보 (0x0100 = 256): MODEL_ID 0x5048이 나오면 통신 성공**
```bash
mbpoll -m rtu -a 2 -b 9600 -P none -0 -t 4:hex -r 256 -c 4 -1 /dev/tty.usbserial-XXXX
```

**2. BOQU 호환 pH 읽기 (레지스터 1, ×0.01): 교정 전 가상 pH 7.00 → 약 686 (오프셋 +8 mV 때문)**
```bash
mbpoll -m rtu -a 2 -b 9600 -P none -0 -t 4 -r 1 -c 1 -1 /dev/tty.usbserial-XXXX
```

**3. 3점 교정 (BOQU 호환 레지스터 13, 즉시 확정)**
1. 파란 LED가 꺼진 상태(pH 7.00)에서 1을 씁니다.
2. 버튼을 한 번 눌러(파랑 켜짐, 4.01) 30초쯤 기다린 뒤 2를 씁니다.
3. 버튼을 다시 눌러(빠른 깜빡임, 10.01) 30초쯤 기다린 뒤 3을 씁니다.

기다리는 이유는 필터(FILTER_DEPTH)가 새 값으로 바뀔 시간이 필요하기 때문입니다.
```bash
mbpoll -m rtu -a 2 -b 9600 -P none -0 -t 4 -r 13 -1 /dev/tty.usbserial-XXXX 1
```
레지스터 13을 다시 읽어 0이 나오면 교정 성공입니다(0x40, 0x20 같은 값은 실패 원인 코드).

**4. 교정 결과 확인 (0x0502 = 1282): 오프셋 ≈ 80(+8.0 mV), 산·알칼리 기울기 ≈ 970(97.0 %)이면 정상**
```bash
mbpoll -m rtu -a 2 -b 9600 -P none -0 -t 4 -r 1282 -c 3 -1 /dev/tty.usbserial-XXXX
```
교정 후 pH를 다시 읽으면 7.00 근처(700)여야 합니다.

**5. 전원을 껐다 켜서 교정값 유지 확인:** 플래시 저장(섹터 10·11)을 시험합니다.

## 디버깅

VS Code에 PlatformIO IDE 확장을 설치하고 `firmware/` 폴더를 엽니다. 환경을 `disco_f407vg`로 고르고 Run and Debug에서 "PIO Debug"를 실행하면 브레이크포인트를 쓸 수 있습니다. 명령줄에서는 `pio debug -e disco_f407vg --interface=gdb`로 실행합니다.

## G0 포트와 다른 점

| | G0 (양산) | F4 (이 포트) |
|---|---|---|
| Modbus UART | USART1, 하드웨어 DE + 수신 타임아웃 | USART2, DE는 GPIO, 프레임 끝은 1 ms 틱으로 3.5문자 판정(+1 ms 여유) |
| 클럭 | HSI 16 MHz | HSE 8 MHz → PLL 168 MHz (HSE 실패 시 HSI) |
| 설정 저장 | 2 KB 페이지 2개 | 128 KB 섹터 10·11. 지우는 데 1–2 s 걸려 그동안 통신이 멈춤 |
| 워치독 | 약 4 s | 약 8 s (섹터 지우기 여유) |
| ADC SPI | SPI1 | SPI2 (SPI1은 보드 가속도계) |
| FPU | 없음 | 있지만 사용하지 않음 (소프트 float. 시험용이라 G0와 같은 조건으로 둠) |
