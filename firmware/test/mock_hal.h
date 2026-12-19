#ifndef MOCK_HAL_H
#define MOCK_HAL_H

#include <stdbool.h>
#include <stdint.h>

extern uint32_t mock_ms;
extern uint8_t mock_flash[2][512];
extern bool mock_flash_written[2];
extern int mock_uart_calls;
extern uint16_t mock_uart_baud, mock_uart_parity;
extern int mock_reboots;

void mock_reset(void);

#endif
