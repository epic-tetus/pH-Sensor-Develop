# 펌웨어 (1단계)

배액 상시 측정용 pH 센서의 STM32G0 펌웨어입니다. Modbus RTU 슬레이브로 동작하고, 레지스터 맵은 [`docs/custom_ph_modbus_map.md`](../docs/custom_ph_modbus_map.md) v0.2를 따릅니다.

## 구조

| 폴더 | 내용 | 하드웨어 의존 |
|---|---|---|
| `core/` | Modbus 처리, 레지스터 맵, pH 계산·교정, 표준액 온도 보정, 측정 필터·안정 판정, 24시간 통계, 알람, 플래시 설정(이중 슬롯 + CRC) | 없음 (`hal.h`만 사용) |
| `drivers/` | ADS1220(24비트 ADC), SHT40(하우징 습도) | 없음 (SPI·I2C 함수 포인터) |
| `port/stm32g0/` | 클럭, USART1 RS485(하드웨어 DE + 수신 타임아웃), SPI1, I2C1, 플래시, 워치독, 비차단 ADC 샘플러, 메인 루프 | STM32G0 HAL |
| `port/stm32f4/` | STM32F4DISCOVERY 개발 환경 시험용 포트 (가상 전극 모드) → [README](port/stm32f4/README.md) | STM32F4 HAL |
| `test/` | 호스트 테스트 (가짜 HAL, 가상 전극) | 없음 |

## 호스트 테스트 (맥에서 바로 실행)

```bash
cd firmware && make test
```

테스트 171개가 있습니다. BOQU 매뉴얼의 예제 프레임을 그대로 보내 응답을 바이트 단위로 비교합니다. 다루는 범위는 다음과 같습니다.
- 3점 교정과 실패 응답
- 표준액 온도 보정
- 비동기 교정과 시간 초과
- 예외 규칙(블록 밖, 32비트 반쪽, 잠금)
- 플래시 손상 복구
- 주소·통신속도 변경
- 포터블 비교와 오프셋 보정
- 온도센서 단선
- 노이즈 판정

## 보드 빌드 (NUCLEO-G031K8)

PlatformIO(`framework = stm32cube`, ST 공식 STM32CubeG0 HAL 1.6.3, GCC 7.2.1)를 씁니다. 처음 한 번만 설치합니다.

```bash
python3 -m venv ~/.platformio/penv && ~/.platformio/penv/bin/pip install platformio
```

```bash
cd firmware && ~/.platformio/penv/bin/pio run
```

빌드 환경은 두 개입니다. `nucleo_g031k8`은 시제품 보드용이고, `g030k8`은 양산 MCU STM32G030K8T6용입니다. 같은 소스로 둘 다 빌드되며, NUCLEO-G031K8에서 g030k8 바이너리도 시험할 수 있습니다. 근거는 [`docs/hw/mcu_selection.md`](../docs/hw/mcu_selection.md)에 있습니다.

```bash
cd firmware && ~/.platformio/penv/bin/pio run -t upload
```

빌드 상태(2026-12-19): 컴파일·링크 성공, `-Wall -Wextra -Wdouble-promotion` 경고 0개. Flash 27.4 KB(G030은 26.7 KB) / 60 KB, RAM 3.1 KB / 8 KB.
> ⚠ **실제 보드에서는 아직 돌려보지 않았습니다.** RS485 송수신, ADS1220·SHT40 통신, 플래시 저장은 보드가 도착하면 확인해야 합니다.

- HAL 설정은 `port/stm32g0/stm32g0xx_hal_conf.h`를 씁니다. `platformio.ini`의 `custom_config_header = yes`가 없으면 PlatformIO가 모든 모듈을 켠 템플릿으로 조용히 바꿔 버립니다.
- 클럭은 HSI 16 MHz 직결입니다. 플래시 마지막 4 KB(2페이지)는 설정 저장용입니다. `board_upload.maximum_size = 61440`으로 코드가 그 영역을 넘으면 빌드가 실패합니다.
- VS Code를 쓰면 PlatformIO IDE 확장으로 같은 프로젝트(`firmware/`)를 열어 빌드·업로드·ST-LINK 디버깅을 할 수 있습니다.

핀 배치는 `port/stm32g0/bsp.h`에 있습니다. ADC의 CS(PA4)와 DRDY(PA8)는 Nucleo 헤더 위치를 아직 확인하지 않았습니다.

## 동작 요약

- **샘플링:** 1초마다 pH를 8회 변환해 평균내고, 측온저항을 1회 잽니다. 60초마다 절연측 AVDD를 자가진단합니다.
- **필터:** FILTER_DEPTH개 이동평균을 씁니다. 노이즈와 드리프트는 최근 30초 창으로 계산합니다.
- **게시:** MEAS_INTERVAL(기본 10초)마다 B블록 측정값과 MEAS_SEQ를 갱신합니다.
- **교정:**
  - 본 맵(0x0511): 안정 판정 후 자동 확정, 최대 300초
  - BOQU 호환(레지스터 13): 명령을 받는 즉시 확정
  - 교정 수용 한계: 기울기 80–110 %, 오프셋 ±60 mV, 온도 5–50 ℃
- **설정 저장:**
  - G블록 변경은 0x0800 명령 2를 실행해야 플래시에 남습니다.
  - 교정값, 전극 정보, 호환 영역 쓰기는 2초 뒤 자동으로 저장합니다.
  - 플래시는 마지막 2페이지를 번갈아 씁니다.
- **통신 변경:** 주소·속도 변경은 응답을 보낸 뒤 적용합니다.
- **2·3단계 값:** D블록, 이벤트 로그, 알람 비트 0–5·18·21은 무효값(0xFFFF)으로 응답합니다. 주소는 확보되어 있습니다.
