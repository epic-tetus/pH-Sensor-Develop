#include "ads1220.h"

#define CMD_RESET 0x06u
#define CMD_START 0x08u
#define CMD_RDATA 0x10u
#define CMD_RREG(r, n) (uint8_t)(0x20u | ((r) << 2) | ((n) - 1u))
#define CMD_WREG(r, n) (uint8_t)(0x40u | ((r) << 2) | ((n) - 1u))

static void write_cfg(const ads1220_io_t *io, const ads1220_cfg_t *cfg)
{
    io->cs(true);
    io->xfer(CMD_WREG(0, 4));
    for (int i = 0; i < 4; i++) io->xfer(cfg->r[i]);
    io->cs(false);
}

bool ads1220_init(const ads1220_io_t *io, const ads1220_cfg_t *cfg)
{
    io->cs(true);
    io->xfer(CMD_RESET);
    io->cs(false);
    io->delay_ms(1);
    write_cfg(io, cfg);
    uint8_t rb[4];
    io->cs(true);
    io->xfer(CMD_RREG(0, 4));
    for (int i = 0; i < 4; i++) rb[i] = io->xfer(0xFF);
    io->cs(false);
    for (int i = 0; i < 4; i++) {
        if (rb[i] != cfg->r[i]) return false; /* SPI 결선·칩 이상 */
    }
    return true;
}

bool ads1220_start(const ads1220_io_t *io, const ads1220_cfg_t *cfg)
{
    write_cfg(io, cfg);
    io->cs(true);
    io->xfer(CMD_START);
    io->cs(false);
    return true;
}

bool ads1220_ready(const ads1220_io_t *io) { return io->drdy_low(); }

int32_t ads1220_read(const ads1220_io_t *io)
{
    io->cs(true);
    io->xfer(CMD_RDATA);
    uint32_t v = 0;
    for (int i = 0; i < 3; i++) v = (v << 8) | io->xfer(0xFF);
    io->cs(false);
    if (v & 0x800000u) v |= 0xFF000000u;
    return (int32_t)v;
}

float ads1220_volts(int32_t code, float vref, int gain)
{
    return (float)code * vref / ((float)gain * 8388608.0f);
}

float ads1220_ratio_ohm(int32_t code, float rref, int gain)
{
    return rref * (float)code / ((float)gain * 8388608.0f);
}

bool ads1220_saturated(int32_t code) { return code >= 0x7FFF00 || code <= -0x7FFF00; }
