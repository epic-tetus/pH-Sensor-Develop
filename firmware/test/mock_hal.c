/* 호스트 테스트용 HAL: 가짜 시계, RAM 저장소, UART 재설정/재부팅 기록 */
#include <string.h>

#include "hal.h"
#include "mock_hal.h"

uint32_t mock_ms;
uint8_t mock_flash[2][512];
bool mock_flash_written[2];
int mock_uart_calls;
uint16_t mock_uart_baud = 0xFFFF, mock_uart_parity = 0xFFFF;
int mock_reboots;

void mock_reset(void)
{
    mock_ms = 0;
    memset(mock_flash, 0xFF, sizeof(mock_flash));
    mock_flash_written[0] = mock_flash_written[1] = false;
    mock_uart_calls = 0;
    mock_uart_baud = mock_uart_parity = 0xFFFF;
    mock_reboots = 0;
}

uint32_t hal_millis(void) { return mock_ms; }

bool hal_storage_read(int slot, void *buf, uint32_t len)
{
    if (slot < 0 || slot > 1 || len > sizeof(mock_flash[0])) return false;
    memcpy(buf, mock_flash[slot], len);
    return true;
}

bool hal_storage_write(int slot, const void *buf, uint32_t len)
{
    if (slot < 0 || slot > 1 || len > sizeof(mock_flash[0]) || (len % 8) != 0) return false;
    memset(mock_flash[slot], 0xFF, sizeof(mock_flash[slot]));
    memcpy(mock_flash[slot], buf, len);
    mock_flash_written[slot] = true;
    return true;
}

void hal_uart_config(uint16_t baud_enum, uint16_t parity_enum)
{
    mock_uart_calls++;
    mock_uart_baud = baud_enum;
    mock_uart_parity = parity_enum;
}

void hal_reboot(void) { mock_reboots++; }
