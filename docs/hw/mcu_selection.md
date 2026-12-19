# MCU 선정: 재고·가격·기능 비교

조사일: 2026-12-19 (재고·가격은 이날 스냅샷이며 매일 바뀝니다)
결론: **양산 MCU는 STM32G030K8T6**로 정합니다. 시제품은 지금처럼 NUCLEO-G031K8로 개발하고, 양산 보드에는 G030을 올립니다. 두 칩은 LQFP32 핀 배치가 같아서 PCB를 바꿀 필요가 없습니다.

---

## 1. 선정 기준

재고가 많은 칩은 수요가 많고 생산이 꾸준해서 구하기 쉽고, 가격이 안정적이며, 물류비도 덜 듭니다. 그래서 아래 순서로 봤습니다.

1. **기능 필수 조건을 만족할 것**
2. **유통 재고가 많을 것** (DigiKey, LCSC 실재고 수량)
3. **100개·1,000개 단가가 낮을 것**
4. 지금 설계(LQFP32, G0 HAL)와 호환될 것

**기능 필수 조건** (현재 펌웨어 기준 Flash 27 KB, RAM 3.1 KB):
| 항목 | 조건 | 이유 |
|---|---|---|
| Flash / RAM | ≥ 64 KB / ≥ 8 KB | 2·3단계 진단과 로그 여유 |
| USART | 하드웨어 **DE** + **수신 타임아웃(RTO)** | Modbus 송신 방향 자동 전환, 3.5문자 프레임 끝 감지 |
| 기타 | SPI 1, I2C 1, IWDG, 플래시 페이지 지우기, −40~85 ℃ | ADS1220, SHT40, 설정 저장 |
| 패키지 | LQFP32 우선 | 손납땜, 현재 핀 배치 유지 |

> **USART 주의:** C0·G0x0 계열은 "Full" USART(USART1)만 RTO가 있고, "Basic" USART(USART2)는 DE만 지원합니다. F030도 USART1만 RTO가 있습니다. **어느 칩이든 Modbus는 USART1에 둬야 합니다.** 현재 펌웨어는 이미 USART1(PA9/PA10/PA12)을 씁니다.

---

## 2. 후보 비교

| 부품 | Flash/RAM | 패키지 | Modbus USART | DigiKey 재고 / @100 / @500 | LCSC 재고 / @1000 | 판정 |
|---|---|---|---|---|---|---|
| **STM32G030K8T6** | 64K/8K | LQFP32 | USART1 ✔ | **73,334** / $1.41 / $1.21 | 1,626 / **$0.95** | **채택** |
| STM32G031K8T6 (기존) | 64K/8K | LQFP32 | USART1 ✔ | 14,466 / $1.73 / $1.57 | 534 / $1.57 | 시제품 보드용으로 유지 |
| STM32F030C8T6 | 64K/8K (M0) | LQFP48 | USART1 ✔ | 9,410 / $2.03 / $1.85 | **29,992 / $0.62** | 2순위. PCB·HAL 변경 필요 |
| STM32C071KBT6 | 128K/24K | LQFP32 | USART1 ✔ | **0** / $1.19 / $1.07 | 사실상 없음 | 재고 부족 |
| STM32C051K8T6 | 64K/12K | LQFP32 | USART1 ✔ | **0** / $1.00 / $0.91 | 등록 없음 | 재고 부족 |
| STM32G070KBT6 | 128K/36K | LQFP32 | USART1·2 ✔ | 0 / $1.50 / $1.36 | 1,509 / $1.47 | 더 비쌈 |
| STM32G071KBT6 | 128K | LQFP32 | ✔ | 1,227 / $2.62 / $2.40 | 151 / $2.14 | 비쌈 (Flash 부족 시 승급 후보) |
| STM32F051K8T6 | 64K | LQFP32 | — | — | — | 단가 $5.55로 탈락 |
| STM32C031 | 32K | — | — | — | — | Flash 부족으로 탈락 |

- **DigiKey 리드타임 칸은 판단 근거로 쓰지 않았습니다.** DigiKey는 ST 부품 거의 전부를 "52주"로 일괄 표시합니다. 실제 공장 리드타임은 국내 ST 대리점에 따로 문의해야 합니다.
- 이전 [parts_check.md](parts_check.md)에 적었던 "G031 재고 0개 / 52주"는 테이프&릴(TR) 형번 기준이었습니다. 트레이 형번은 재고가 있습니다.
- 확인하지 못한 것:
  - Mouser 수치 (접속 실패)
  - C051K8의 RAM 용량
  - L0 계열과 C09x
  - C0와 G031 LQFP32의 핀 단위 대응

---

## 3. G030K8을 고른 이유

| | 내용 |
|---|---|
| 재고 | DigiKey 7.3만 개로 G031의 5배. 조사한 후보 중 가장 많음 |
| 가격 | G031보다 DigiKey 기준 18 %, LCSC 1,000개 기준 39 % 저렴 ($0.95) |
| 호환 | G031과 같은 G0 다이, LQFP32 핀 배치 동일 → 캐리어 보드·양산 PCB를 그대로 씀 |
| 펌웨어 | 같은 STM32CubeG0 HAL. 디바이스 정의만 바뀜. **`pio run -e g030k8` 빌드 확인 완료** (Flash 26.7 KB, RAM 3.1 KB, 경고 0개) |
| 잃는 것 | LPUART, LPTIM, 1.7–2.0 V 저전압 동작. 이 설계는 3.3 V이고 이 기능들을 쓰지 않아 영향 없음 |
| 개발 보드 | G030 전용 Nucleo는 없지만 NUCLEO-G031K8에서 g030k8 바이너리를 그대로 시험할 수 있음 |

**F030C8을 2순위로 둔 이유:** LCSC 기준으로는 가장 싸고($0.62) 재고도 가장 많습니다. 하지만 LQFP48이라 PCB를 다시 그려야 하고, HAL이 F0용으로 바뀌어 `port/` 계층을 새로 써야 합니다. DigiKey에서는 오히려 가장 비쌉니다. JLC/LCSC 조립으로 대량 생산할 때 다시 검토합니다.

**C0 계열은 보류합니다.** 단가는 가장 싸고 ST가 G0와 핀 호환이라고 밝히고 있지만(AN5969), 지금은 유통 재고가 거의 없습니다. 재고가 풀리면 다시 봅니다.

---

## 4. 할 일
- [ ] 양산 수량을 정하면 ST 국내 대리점에 G030K8T6 실제 리드타임과 1k·5k 단가를 문의
- [ ] 발주 직전에 DigiKey·LCSC·Mouser 재고를 다시 확인 (이 표는 2026-12-19 기준)
- [ ] 양산 PCB 회로도에 MCU를 G030K8T6로 표기. 실크에는 "G030/G031 호환"으로 표기

## 출처
- DigiKey 상세 페이지: [G030K8T6](https://www.digikey.com/en/products/detail/stmicroelectronics/STM32G030K8T6/10326689), [G031K8T6](https://www.digikey.com/en/products/detail/stmicroelectronics/STM32G031K8T6/10300267), [F030C8T6](https://www.digikey.com/en/products/detail/stmicroelectronics/STM32F030C8T6/4357252), [C071KBT6](https://www.digikey.com/en/products/detail/stmicroelectronics/STM32C071KBT6/24770022), [C051K8T6](https://www.digikey.com/en/products/detail/stmicroelectronics/STM32C051K8T6/25935623), [G070KBT6](https://www.digikey.com/en/products/detail/stmicroelectronics/STM32G070KBT6/10326752), [G071KBT6](https://www.digikey.com/en/products/detail/stmicroelectronics/STM32G071KBT6/9817788)
- LCSC: C431631 (G030K8T6), C432203 (G031K8T6), C23922 (F030C8T6), C529339 (G070KBT6), C529348 (G071KBT6)
- USART 기능 표: RM0454 (G0x0), RM0444 (G0x1), RM0490 (C0), RM0360 (F030)
- 핀 호환: ST AN5969 (STM32G0 ↔ STM32C0 이전 가이드)
