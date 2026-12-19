#ifndef SETTINGS_H
#define SETTINGS_H

#include <stdbool.h>
#include <stdint.h>

/* G블록(0x0700–0x073F) 레지스터 오프셋. 레지스터 이미지(uint16_t g[G_REG_COUNT])를 그대로 플래시에 저장한다. */
enum {
    G_UNLOCK = 0x00,
    G_SLAVE_ADDR = 0x01,
    G_BAUD = 0x02,          /* 0=4800 1=9600 2=19200 3=38400 */
    G_PARITY = 0x03,        /* 0=8N1 1=8E1 2=8O1 3=8N2 */
    G_TEMP_MODE = 0x04,     /* 0=수동 1=자동 */
    G_TEMP_MANUAL = 0x05,   /* i16 ×0.1 ℃ */
    G_MEAS_INTERVAL = 0x06, /* s */
    G_FILTER_DEPTH = 0x07,
    G_DIAG_INTERVAL = 0x08,
    G_DIAG_SETTLE = 0x09,
    G_COMPAT_MODE = 0x0A,
    G_TEMP_SENSOR = 0x0B,   /* 0=PT1000 1=PT100 (v0.2 추가) */
    G_TEMP_OFFSET = 0x0C,   /* i16 ×0.1 ℃ (v0.2 추가) */

    G_TH_DRY_GLASS_Z = 0x10,
    G_TH_GLASS_Z_HIGH = 0x11,
    G_TH_GLASS_Z_LOW = 0x12,
    G_TH_REF_Z_HIGH = 0x13,
    G_TH_ELYTE_LOW = 0x14,
    G_TH_ELYTE_EMPTY = 0x15,
    G_TH_SLOPE_MIN = 0x16,  /* ×0.1 % */
    G_TH_SLOPE_MAX = 0x17,
    G_TH_OFFSET_MAX = 0x18, /* ×0.1 mV */
    G_TH_CAL_DAYS = 0x19,
    G_TH_REF_DIFF = 0x1A,   /* ×0.01 pH */
    G_TH_PH_NOISE = 0x1B,   /* ×0.001 pH */
    G_TH_UNSTABLE_MIN = 0x1C,
    G_TH_BOARD_RH = 0x1D,   /* ×0.1 %RH */
    G_TH_SUPPLY_MIN = 0x1E,
    G_TH_SUPPLY_MAX = 0x1F,
    G_TH_ELECTRODE_LIFE = 0x20,
    G_TH_DRY_REF_Z = 0x21,

    G_REG_COUNT = 0x40
};

#define G_UNLOCK_KEY 0xA55Au

typedef struct {
    uint8_t off;
    uint8_t is_signed;
    int32_t min;
    int32_t max;
    int32_t def;
} g_desc_t;

void settings_defaults(uint16_t *g);
const g_desc_t *settings_find(uint8_t off);
bool settings_valid(uint8_t off, uint16_t v);

static inline int16_t g_i16(const uint16_t *g, uint8_t off) { return (int16_t)g[off]; }

#endif
