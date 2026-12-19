#ifndef SHT40_H
#define SHT40_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Sensirion SHT40 하우징 내부 온습도 (I2C 0x44) */
#define SHT40_ADDR 0x44u

typedef struct {
    bool (*write)(uint8_t addr7, const uint8_t *d, size_t n);
    bool (*read)(uint8_t addr7, uint8_t *d, size_t n);
    void (*delay_ms)(uint32_t ms);
} sht40_io_t;

uint8_t sht40_crc8(const uint8_t *d, size_t n);
/* 고정밀 측정 (약 9 ms 대기) */
bool sht40_measure(const sht40_io_t *io, float *temp_c, float *rh);
/* 6바이트 응답 해석 (CRC 검사 포함) */
bool sht40_decode(const uint8_t raw[6], float *temp_c, float *rh);

#endif
