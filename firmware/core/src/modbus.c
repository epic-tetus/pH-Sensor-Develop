#include "modbus.h"
#include "crc.h"

#include <string.h>

static uint16_t be16(const uint8_t *p) { return (uint16_t)((p[0] << 8) | p[1]); }

static size_t finish(uint8_t *r, size_t n)
{
    uint16_t c = crc16_modbus(r, n);
    r[n] = (uint8_t)(c & 0xFFu);
    r[n + 1] = (uint8_t)(c >> 8);
    return n + 2;
}

static size_t exception(mb_slave_t *s, uint8_t *r, uint8_t addr, uint8_t fc, uint8_t code)
{
    s->stats.exceptions++;
    r[0] = addr;
    r[1] = (uint8_t)(fc | 0x80u);
    r[2] = code;
    return finish(r, 3);
}

size_t mb_process(mb_slave_t *s, const uint8_t *req, size_t len, uint8_t *r, size_t resp_max)
{
    if (len < 4 || resp_max < MB_RESP_MAX) {
        return 0;
    }
    uint16_t c = crc16_modbus(req, len - 2);
    if (req[len - 2] != (uint8_t)(c & 0xFFu) || req[len - 1] != (uint8_t)(c >> 8)) {
        s->stats.crc_errors++;
        return 0;
    }

    uint8_t addr = req[0];
    int broadcast = (addr == 0);
    if (!broadcast && addr != s->address) {
        return 0;
    }
    s->stats.rx_frames++;

    uint8_t fc = req[1];
    uint8_t code;

    switch (fc) {
    case 0x03:
    case 0x04: {
        if (broadcast) {
            return 0;
        }
        if (len != 8) {
            return exception(s, r, addr, fc, MB_EX_ILLEGAL_VALUE);
        }
        uint16_t start = be16(req + 2);
        uint16_t qty = be16(req + 4);
        if (qty < 1 || qty > 125) {
            return exception(s, r, addr, fc, MB_EX_ILLEGAL_VALUE);
        }
        uint16_t buf[125];
        code = s->read(s->ctx, start, qty, buf);
        if (code) {
            return exception(s, r, addr, fc, code);
        }
        r[0] = addr;
        r[1] = fc;
        r[2] = (uint8_t)(qty * 2);
        for (uint16_t i = 0; i < qty; i++) {
            r[3 + 2 * i] = (uint8_t)(buf[i] >> 8);
            r[4 + 2 * i] = (uint8_t)(buf[i] & 0xFFu);
        }
        return finish(r, 3u + qty * 2u);
    }

    case 0x06: {
        if (len != 8) {
            return broadcast ? 0 : exception(s, r, addr, fc, MB_EX_ILLEGAL_VALUE);
        }
        uint16_t start = be16(req + 2);
        uint16_t val = be16(req + 4);
        code = s->write(s->ctx, start, 1, &val);
        if (broadcast) {
            return 0;
        }
        if (code) {
            return exception(s, r, addr, fc, code);
        }
        memcpy(r, req, 6);
        return finish(r, 6);
    }

    case 0x10: {
        if (len < 9) {
            return broadcast ? 0 : exception(s, r, addr, fc, MB_EX_ILLEGAL_VALUE);
        }
        uint16_t start = be16(req + 2);
        uint16_t qty = be16(req + 4);
        uint8_t nbytes = req[6];
        if (qty < 1 || qty > 123 || nbytes != qty * 2 || len != 9u + nbytes) {
            return broadcast ? 0 : exception(s, r, addr, fc, MB_EX_ILLEGAL_VALUE);
        }
        uint16_t vals[123];
        for (uint16_t i = 0; i < qty; i++) {
            vals[i] = be16(req + 7 + 2 * i);
        }
        code = s->write(s->ctx, start, qty, vals);
        if (broadcast) {
            return 0;
        }
        if (code) {
            return exception(s, r, addr, fc, code);
        }
        memcpy(r, req, 6);
        return finish(r, 6);
    }

    default:
        return broadcast ? 0 : exception(s, r, addr, fc, MB_EX_ILLEGAL_FUNCTION);
    }
}
