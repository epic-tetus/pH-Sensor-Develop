#ifndef MODBUS_H
#define MODBUS_H

#include <stddef.h>
#include <stdint.h>

/* Modbus RTU 슬레이브 프레임 처리 (하드웨어 독립).
 * 포트 계층이 3.5문자 무신호로 프레임을 끊어 mb_process()에 넘기고,
 * 반환된 응답(길이 0이면 응답 없음)을 송신한다. */

#define MB_EX_ILLEGAL_FUNCTION  0x01u
#define MB_EX_ILLEGAL_ADDRESS   0x02u
#define MB_EX_ILLEGAL_VALUE     0x03u
#define MB_EX_DEVICE_FAILURE    0x04u

#define MB_RESP_MAX 256u

/* 0 = 정상, 그 외 = 예외 코드 */
typedef uint8_t (*mb_read_fn)(void *ctx, uint16_t addr, uint16_t n, uint16_t *out);
typedef uint8_t (*mb_write_fn)(void *ctx, uint16_t addr, uint16_t n, const uint16_t *vals);

typedef struct {
    uint16_t rx_frames;   /* 자기 주소(또는 브로드캐스트)로 받은 정상 프레임 */
    uint16_t crc_errors;
    uint16_t exceptions;
} mb_stats_t;

typedef struct {
    uint8_t address;
    mb_read_fn read;
    mb_write_fn write;
    void *ctx;
    mb_stats_t stats;
} mb_slave_t;

/* 지원: FC03, FC04(=FC03과 동일 맵), FC06, FC16. 주소 0 = 브로드캐스트(쓰기만, 응답 없음).
 * resp 버퍼는 MB_RESP_MAX 바이트 이상. 반환: 응답 길이(0 = 응답 안 함) */
size_t mb_process(mb_slave_t *s, const uint8_t *req, size_t len, uint8_t *resp, size_t resp_max);

#endif
