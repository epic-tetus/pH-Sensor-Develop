#ifndef ADS1220_H
#define ADS1220_H

#include <stdbool.h>
#include <stdint.h>

/* TI ADS1220 24비트 ADC 드라이버 (SPI 모드 1, 비차단 단발 변환).
 * 결선 (docs/hw/phase1_circuit.md):
 *   AIN0 = 유리전극 버퍼 출력, AIN1 = VBIAS(기준전극 전위)
 *   AIN3 = PT1000 상단 + IDAC1 250 µA, AIN2 = PT1000 하단 = Rref 상단 = REFP0, REFN0 = AGND */

typedef struct {
    void (*cs)(bool active);       /* active = CS Low */
    uint8_t (*xfer)(uint8_t b);
    bool (*drdy_low)(void);
    void (*delay_ms)(uint32_t ms);
} ads1220_io_t;

/* 설정 레지스터 4바이트 */
typedef struct {
    uint8_t r[4];
} ads1220_cfg_t;

/* pH: AIN0−AIN1, 이득 2(±1.024 V), 20 SPS, 50/60 Hz 동시 제거, 내부 2.048 V, IDAC 250 µA 상시 → AIN3 */
#define ADS1220_CFG_PH      {{0x02, 0x00, 0x34, 0x80}}
/* PT1000: AIN3−AIN2, 이득 2, 외부 기준(REFP0/REFN0 = Rref 양단, 비율 측정) */
#define ADS1220_CFG_PT1000  {{0x72, 0x00, 0x74, 0x80}}
/* PT100: 같은 결선, 이득 16 */
#define ADS1220_CFG_PT100   {{0x78, 0x00, 0x74, 0x80}}
/* 자가진단: (AVDD−AVSS)/4, 내부 기준, PGA 바이패스 */
#define ADS1220_CFG_AVDD    {{0xD1, 0x00, 0x34, 0x80}}

#define ADS1220_VREF_INT 2.048f

bool ads1220_init(const ads1220_io_t *io, const ads1220_cfg_t *cfg);
bool ads1220_start(const ads1220_io_t *io, const ads1220_cfg_t *cfg); /* 설정 쓰고 START */
bool ads1220_ready(const ads1220_io_t *io);
int32_t ads1220_read(const ads1220_io_t *io);                        /* 24비트 부호 확장 */

float ads1220_volts(int32_t code, float vref, int gain);
/* 비율 측정: R = Rref · code / (gain · 2^23) */
float ads1220_ratio_ohm(int32_t code, float rref, int gain);
bool ads1220_saturated(int32_t code);

#endif
