/* ADS1220 / SHT40 드라이버 테스트 (가짜 SPI·I2C) */
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "ads1220.h"
#include "sht40.h"

int drv_fail, drv_pass;
#define DCHECK(c) do { if (c) drv_pass++; else { drv_fail++; printf("  FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); } } while (0)

/* 가짜 ADS1220: 레지스터 4개, 명령 해석, 변환 데이터 */
static uint8_t f_reg[4], f_tx[64], f_rx_mode, f_wr_reg, f_wr_left, f_rd_left, f_rd_idx;
static int f_ntx, f_starts;
static uint32_t f_data;
static int f_data_idx;
static bool f_cs;

static void f_cs_fn(bool a) { f_cs = a; if (!a) { f_rx_mode = 0; f_wr_left = f_rd_left = 0; f_data_idx = -1; } }
static uint8_t f_xfer(uint8_t b)
{
    if (f_ntx < 64) f_tx[f_ntx++] = b;
    if (f_wr_left) { f_reg[f_wr_reg++] = b; f_wr_left--; return 0; }
    if (f_rd_left) { f_rd_left--; return f_reg[f_rd_idx++]; }
    if (f_data_idx >= 0) { uint8_t v = (uint8_t)(f_data >> (16 - 8 * f_data_idx)); f_data_idx++; return v; }
    if ((b & 0xF0) == 0x40) { f_wr_reg = (b >> 2) & 3; f_wr_left = (uint8_t)((b & 3) + 1); }
    else if ((b & 0xF0) == 0x20) { f_rd_idx = (b >> 2) & 3; f_rd_left = (uint8_t)((b & 3) + 1); }
    else if (b == 0x08) f_starts++;
    else if (b == 0x10) f_data_idx = 0;
    else if (b == 0x06) memset(f_reg, 0, 4);
    return 0;
}
static bool f_drdy(void) { return true; }
static void f_delay(uint32_t ms) { (void)ms; }

static const uint8_t *i2c_resp;
static bool i_write(uint8_t a, const uint8_t *d, size_t n) { return a == SHT40_ADDR && n == 1 && d[0] == 0xFD; }
static bool i_read(uint8_t a, uint8_t *d, size_t n) { (void)a; memcpy(d, i2c_resp, n); return true; }

void test_drivers(void)
{
    puts("[드라이버: ADS1220 / SHT40]");
    ads1220_io_t io = {f_cs_fn, f_xfer, f_drdy, f_delay};
    f_data_idx = -1;
    ads1220_cfg_t ph = ADS1220_CFG_PH;
    DCHECK(ads1220_init(&io, &ph));
    DCHECK(f_tx[0] == 0x06 && f_tx[1] == 0x43 && f_tx[2] == 0x02);
    DCHECK(memcmp(f_reg, ph.r, 4) == 0);

    ads1220_cfg_t pt = ADS1220_CFG_PT1000;
    ads1220_start(&io, &pt);
    DCHECK(f_reg[0] == 0x72 && f_reg[2] == 0x74 && f_starts == 1);

    f_data = 0xFFFFFE; /* −2 */
    DCHECK(ads1220_read(&io) == -2);
    f_data = 0x400000;
    DCHECK(ads1220_read(&io) == 0x400000);
    /* 이득 2, 내부 2.048 V: 0x400000 → 0.512 V */
    DCHECK(fabsf(ads1220_volts(0x400000, ADS1220_VREF_INT, 2) - 0.512f) < 1e-6f);
    /* PT1000 1000 Ω, Rref 3240 Ω, 이득 2 → code = 1000/3240·2·2^23 */
    int32_t code = (int32_t)lroundf(1000.0f / 3240.0f * 2.0f * 8388608.0f);
    DCHECK(fabsf(ads1220_ratio_ohm(code, 3240.0f, 2) - 1000.0f) < 0.01f);
    DCHECK(ads1220_saturated(0x7FFFFF) && !ads1220_saturated(0x100000));

    /* SHT40: 데이터시트 CRC 예제 0xBEEF → 0x92 */
    uint8_t be[2] = {0xBE, 0xEF};
    DCHECK(sht40_crc8(be, 2) == 0x92);
    uint8_t raw[6] = {0x66, 0x66, 0, 0x80, 0x00, 0};
    raw[2] = sht40_crc8(raw, 2);
    raw[5] = sht40_crc8(raw + 3, 2);
    i2c_resp = raw;
    sht40_io_t sio = {i_write, i_read, f_delay};
    float t, h;
    DCHECK(sht40_measure(&sio, &t, &h));
    DCHECK(fabsf(t - 25.0f) < 0.01f);  /* 0x6666 → 25.0 ℃ */
    DCHECK(fabsf(h - 56.5f) < 0.01f);  /* 0x8000 → 56.5 %RH */
    raw[5] ^= 1;
    DCHECK(!sht40_measure(&sio, &t, &h));
}
