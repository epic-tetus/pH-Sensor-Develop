#ifndef HAL_H
#define HAL_H

#include <stdbool.h>
#include <stdint.h>

/* 코어가 포트 계층에 요구하는 함수. STM32G0 구현은 port/stm32g0, 호스트 테스트 구현은 test/mock_hal.c */

uint32_t hal_millis(void);

/* 설정 저장소: 슬롯 2개(0, 1)를 번갈아 쓴다. len은 8의 배수. */
bool hal_storage_read(int slot, void *buf, uint32_t len);
bool hal_storage_write(int slot, const void *buf, uint32_t len);

/* 응답 송신이 끝난 뒤 호출된다 */
void hal_uart_config(uint16_t baud_enum, uint16_t parity_enum);
void hal_reboot(void);

#endif
