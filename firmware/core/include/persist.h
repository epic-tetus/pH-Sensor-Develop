#ifndef PERSIST_H
#define PERSIST_H

#include <stdbool.h>
#include <stdint.h>

#include "phcalc.h"
#include "settings.h"

#define PERSIST_MAGIC  0x50484346u /* "PHCF" */
#define PERSIST_LAYOUT 1u

typedef struct {
    cal_set_t cur;
    cal_set_t prev;
    uint32_t cal_time;       /* Unix s, 0 = 교정 기록 없음 */
    uint16_t cal_count;
    uint16_t points_used;    /* 현재 세션에서 끝난 점 bit0 중간 bit1 산성 bit2 알칼리 */
    uint16_t buffer_set;
    uint16_t buffer_tcomp;
    int16_t last_temp_x10;
    int16_t last_buffer_x100;
} calib_t;

typedef struct {
    uint16_t electrode_sn[8];
    uint32_t install_time;
    uint16_t electrode_type;
    uint16_t reservoir_volume;
    uint16_t solution_ground;
    uint16_t _pad;
} devinfo_t;

typedef struct {
    int16_t ph_last;
    int16_t sensor_at_input;
    int16_t diff_last;
    int16_t diff_prev;
    uint32_t time_last;
    uint16_t count;
    uint16_t valid;
} refcmp_t;

typedef struct {
    uint32_t magic;
    uint16_t layout;
    uint16_t size;
    uint32_t seq;
    uint16_t g[G_REG_COUNT]; /* 저장된 G블록 (런타임 값은 app.g) */
    calib_t cal;
    devinfo_t dev;
    refcmp_t ref;
    uint16_t reset_count;
    uint16_t _pad;
    uint32_t flash_write_count;
    uint32_t _pad2;
    uint32_t crc;            /* 마지막 필드 */
} persist_t;

void persist_defaults(persist_t *p);
void persist_cal_defaults(calib_t *c);
enum { PERSIST_OK = 0, PERSIST_BLANK = 1, PERSIST_CORRUPT = 2 };
/* 두 슬롯 중 유효하고 seq가 큰 쪽을 읽는다. 둘 다 무효면 기본값을 채운다.
 * BLANK = 두 슬롯 모두 지워진 상태(첫 부팅), CORRUPT = 데이터는 있으나 CRC 불량 */
int persist_load(persist_t *p);
bool persist_save(persist_t *p);

#endif
