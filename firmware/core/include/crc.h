#ifndef CRC_H
#define CRC_H

#include <stddef.h>
#include <stdint.h>

/* Modbus RTU CRC-16 (poly 0xA001 reflected, init 0xFFFF). 전송 순서: 하위 바이트 먼저 */
uint16_t crc16_modbus(const uint8_t *data, size_t len);

/* CRC-32 (IEEE 802.3, reflected 0xEDB88320) — 플래시 설정 무결성 검사용 */
uint32_t crc32_calc(const void *data, size_t len);

#endif
