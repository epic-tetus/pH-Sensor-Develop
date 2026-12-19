#ifndef RS485_H
#define RS485_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define RS485_FRAME_MAX 256u

void rs485_init_pins(void);
bool rs485_config(uint16_t baud_enum, uint16_t parity_enum);
size_t rs485_take_frame(uint8_t *out); /* 완성된 프레임이 없으면 0. 메인 루프에서 자주 호출 */
void rs485_send(const uint8_t *d, size_t n);

#endif
