#include "sht40.h"

uint8_t sht40_crc8(const uint8_t *d, size_t n)
{
    uint8_t c = 0xFF;
    for (size_t i = 0; i < n; i++) {
        c ^= d[i];
        for (int b = 0; b < 8; b++) c = (c & 0x80u) ? (uint8_t)((c << 1) ^ 0x31u) : (uint8_t)(c << 1);
    }
    return c;
}

bool sht40_decode(const uint8_t raw[6], float *temp_c, float *rh)
{
    if (sht40_crc8(raw, 2) != raw[2] || sht40_crc8(raw + 3, 2) != raw[5]) return false;
    uint16_t t = (uint16_t)((raw[0] << 8) | raw[1]);
    uint16_t h = (uint16_t)((raw[3] << 8) | raw[4]);
    *temp_c = -45.0f + 175.0f * (float)t / 65535.0f;
    float r = -6.0f + 125.0f * (float)h / 65535.0f;
    *rh = r < 0.0f ? 0.0f : (r > 100.0f ? 100.0f : r);
    return true;
}

bool sht40_measure(const sht40_io_t *io, float *temp_c, float *rh)
{
    uint8_t cmd = 0xFD;
    uint8_t raw[6];
    if (!io->write(SHT40_ADDR, &cmd, 1)) return false;
    io->delay_ms(10);
    if (!io->read(SHT40_ADDR, raw, 6)) return false;
    return sht40_decode(raw, temp_c, rh);
}
