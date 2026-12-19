#include "settings.h"

#include <stddef.h>
#include <string.h>

/* 임계값 기본값은 맵 문서 G블록과 같다 (파일럿 후 확정할 임시값). */
static const g_desc_t g_table[] = {
    {G_SLAVE_ADDR, 0, 1, 247, 2},
    {G_BAUD, 0, 0, 3, 1},
    {G_PARITY, 0, 0, 3, 0},
    {G_TEMP_MODE, 0, 0, 1, 1},
    {G_TEMP_MANUAL, 1, -100, 1000, 250},
    {G_MEAS_INTERVAL, 0, 1, 3600, 10},
    {G_FILTER_DEPTH, 0, 1, 30, 5},
    {G_DIAG_INTERVAL, 0, 1, 1440, 60},
    {G_DIAG_SETTLE, 0, 0, 600, 60},
    {G_COMPAT_MODE, 0, 0, 1, 1},
    {G_TEMP_SENSOR, 0, 0, 1, 0},
    {G_TEMP_OFFSET, 1, -100, 100, 0},

    {G_TH_DRY_GLASS_Z, 0, 1, 65534, 3000},
    {G_TH_GLASS_Z_HIGH, 0, 1, 65534, 1500},
    {G_TH_GLASS_Z_LOW, 0, 1, 65534, 5},
    {G_TH_REF_Z_HIGH, 0, 1, 65534, 500},
    {G_TH_ELYTE_LOW, 0, 0, 1000, 300},
    {G_TH_ELYTE_EMPTY, 0, 0, 1000, 100},
    {G_TH_SLOPE_MIN, 0, 800, 1100, 900},
    {G_TH_SLOPE_MAX, 0, 900, 1200, 1050},
    {G_TH_OFFSET_MAX, 0, 10, 1000, 300},
    {G_TH_CAL_DAYS, 0, 1, 365, 30},
    {G_TH_REF_DIFF, 0, 1, 500, 20},
    {G_TH_PH_NOISE, 0, 1, 1000, 20},
    {G_TH_UNSTABLE_MIN, 0, 1, 1440, 30},
    {G_TH_BOARD_RH, 0, 100, 1000, 700},
    {G_TH_SUPPLY_MIN, 0, 0, 6000, 900},
    {G_TH_SUPPLY_MAX, 0, 0, 6000, 3000},
    {G_TH_ELECTRODE_LIFE, 0, 0, 1000, 200},
    {G_TH_DRY_REF_Z, 0, 1, 65534, 20000},
};

void settings_defaults(uint16_t *g)
{
    memset(g, 0, G_REG_COUNT * sizeof(uint16_t));
    for (size_t i = 0; i < sizeof(g_table) / sizeof(g_table[0]); i++) {
        g[g_table[i].off] = (uint16_t)g_table[i].def;
    }
}

const g_desc_t *settings_find(uint8_t off)
{
    for (size_t i = 0; i < sizeof(g_table) / sizeof(g_table[0]); i++) {
        if (g_table[i].off == off) {
            return &g_table[i];
        }
    }
    return NULL;
}

bool settings_valid(uint8_t off, uint16_t v)
{
    const g_desc_t *d = settings_find(off);
    if (!d) {
        return false;
    }
    int32_t x = d->is_signed ? (int32_t)(int16_t)v : (int32_t)v;
    return x >= d->min && x <= d->max;
}
