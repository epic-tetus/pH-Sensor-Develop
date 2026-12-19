#ifndef APP_H
#define APP_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "meas.h"
#include "modbus.h"
#include "persist.h"
#include "phcalc.h"

/* 알람 비트 (맵 C블록) */
enum {
    AL_NOT_IMMERSED = 0, AL_ELECTROLYTE_LOW, AL_ELECTROLYTE_EMPTY, AL_REF_Z_HIGH, AL_GLASS_Z_LOW,
    AL_GLASS_Z_HIGH, AL_SLOPE_OUT, AL_OFFSET_OUT, AL_CAL_OVERDUE, AL_REF_DRIFT_HIGH,
    AL_NOISE_HIGH, AL_UNSTABLE, AL_TEMP_SENSOR_OPEN, AL_TEMP_SENSOR_SHORT, AL_TEMP_OUT_OF_RANGE,
    AL_HOUSING_RH_HIGH, AL_SUPPLY_FAULT, AL_ADC_SELFTEST_FAIL, AL_LEVEL_SENSOR_FAULT,
    AL_CONFIG_CRC_ERROR, AL_TIME_NOT_SYNCED, AL_ELECTRODE_LIFE_LOW, AL_COUNT
};

/* CAL_STATE */
enum { CAL_IDLE = 0, CAL_BUSY = 1, CAL_OK = 2, CAL_FAIL = 3 };

/* 안정 판정 / 교정 타이밍 */
#define STABLE_DRIFT_PH_PER_MIN 0.010f
#define CAL_TIMEOUT_S           300u
#define SAVE_DELAY_MS           2000u
#define UNLOCK_S                60u

typedef struct {
    char device_sn[16];     /* A블록 DEVICE_SN (MCU UID 기반) */
    uint16_t reset_reason;  /* 0=전원 1=워치독 2=저전압 3=명령 4=FW 업데이트 5=기타 */
} app_init_t;

typedef struct {
    persist_t p;            /* 플래시 이미지 */
    uint16_t g[G_REG_COUNT];/* 런타임 G블록 */
    bool config_crc_error;
    bool save_pending;
    uint32_t save_due_ms;

    /* 시간 */
    uint32_t last_ms;
    uint32_t ms_accum;
    uint32_t uptime_s;
    bool time_synced;
    uint32_t time_base_unix;
    uint32_t time_base_uptime;

    /* 샘플 / 측정 */
    meas_win_t win;
    bool mv_ok;             /* 최근 샘플 유효 */
    float mv_filt;          /* FILTER_DEPTH 이동평균 */
    float temp_meas;        /* 측정 온도(오프셋 적용), NaN = 무효 */
    int temp_status;        /* TEMP_OK / OPEN / SHORT */
    float temp_used;        /* 보상에 쓴 온도 */
    float ph_now;           /* 최신 샘플 기준 pH (교정·비교용) */
    float noise_mv, drift_mv_per_s;
    bool stable;
    uint32_t samples_since_reset;

    /* 게시된 측정값 (MEAS_INTERVAL마다 갱신) */
    bool pub_valid;
    float pub_ph, pub_mv, pub_temp;
    bool pub_temp_valid;
    uint16_t meas_seq;
    uint32_t pub_uptime;
    stats24_t stats;

    /* 기기 */
    bool adc_fault;
    bool board_ok;
    float board_temp, board_rh, board_rh_max;
    bool iso_ok;
    float iso_v;
    char device_sn[16];
    uint16_t reset_reason;

    /* 알람 */
    uint32_t alarm_active, alarm_latched;
    uint32_t alarm_start[AL_COUNT];
    uint32_t unstable_since;
    bool ref_alarm_cleared;

    /* 교정 */
    uint16_t cal_state, cal_result;
    int cal_point;
    uint32_t cal_start_uptime;
    uint16_t compat_cal_reg;

    /* 명령 */
    uint16_t cmd_result;
    uint32_t unlock_until;  /* uptime_s */
    uint16_t log_index;

    /* 송신 후 처리 */
    bool pending_comm, pending_reboot;

    mb_slave_t mb;
} app_t;

void app_init(app_t *a, const app_init_t *init);
void app_tick(app_t *a);

/* 포트 → 코어 입력 */
void app_on_sample(app_t *a, bool mv_ok, float mv, float r_temp_ohm); /* 약 1 Hz. r_temp NaN = 읽기 실패 */
void app_on_board(app_t *a, bool ok, float temp_c, float rh);
void app_on_supply(app_t *a, bool ok, float iso_v);
void app_set_adc_fault(app_t *a, bool fault);

size_t app_handle_frame(app_t *a, const uint8_t *req, size_t len, uint8_t *resp, size_t resp_max);
void app_after_tx(app_t *a);

/* 내부 공유 (regmap.c, alarms.c) */
uint32_t app_now_unix(const app_t *a);        /* 동기화 전이면 0 */
void app_request_save(app_t *a);
bool app_unlocked(const app_t *a);
void app_save_settings(app_t *a);              /* 런타임 G → 플래시 */
uint16_t app_cal_start(app_t *a, uint16_t cmd); /* CAL_COMMAND 처리, 0 = 수락 / 예외코드 */
uint16_t app_cal_immediate(app_t *a, int point);/* BOQU 호환: 즉시 확정, 반환 = CAL_RESULT 비트 */
void app_factory_settings(app_t *a);
void app_alarms_update(app_t *a);
uint16_t app_health(const app_t *a);
uint16_t app_action_hint(const app_t *a);
uint16_t app_validity(const app_t *a);
uint16_t app_selftest(const app_t *a);
float app_buffer_ph(const app_t *a, int point, float temp_c);

uint8_t regmap_read(void *ctx, uint16_t addr, uint16_t n, uint16_t *out);
uint8_t regmap_write(void *ctx, uint16_t addr, uint16_t n, const uint16_t *vals);

#endif
