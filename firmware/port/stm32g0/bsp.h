#ifndef BSP_H
#define BSP_H

/* NUCLEO-G031K8 (STM32G031K8T6) 핀 배치.
 * ✔ = UM2591 Rev2 / DS12992 AF 표로 확인 (docs/hw/parts_check.md), ? = 헤더 위치 미확인, 보드 도착 후 확인 */

#include "stm32g0xx_hal.h"

/* RS485: USART1, 하드웨어 DE 사용 */
#define RS485_TX_PORT   GPIOA
#define RS485_TX_PIN    GPIO_PIN_9    /* ✔ D5 (CN3-8), AF1 USART1_TX */
#define RS485_RX_PORT   GPIOA
#define RS485_RX_PIN    GPIO_PIN_10   /* ✔ D4 (CN3-7), AF1 USART1_RX */
#define RS485_DE_PORT   GPIOA
#define RS485_DE_PIN    GPIO_PIN_12   /* ✔ A4 (CN4-8), AF1 USART1_DE. PINREMAP 켜지 말 것 */
#define RS485_AF        GPIO_AF1_USART1

/* ADS1220: SPI1 모드 1 */
#define ADC_SCK_PIN     GPIO_PIN_5    /* ✔ PA5 = A3 (CN4-9) */
#define ADC_MISO_PIN    GPIO_PIN_6    /* ✔ PA6 = A6 (CN4-6) */
#define ADC_MOSI_PIN    GPIO_PIN_7    /* ✔ PA7 = A7 (CN4-5) */
#define ADC_SPI_PORT    GPIOA
#define ADC_SPI_AF      GPIO_AF0_SPI1
#define ADC_CS_PORT     GPIOA
#define ADC_CS_PIN      GPIO_PIN_4    /* ? PA4 */
#define ADC_DRDY_PORT   GPIOA
#define ADC_DRDY_PIN    GPIO_PIN_8    /* ? PA8 */

/* SHT40: I2C1 */
#define I2C_PORT        GPIOB
#define I2C_SCL_PIN     GPIO_PIN_8    /* ✔ D8 (CN3-11) */
#define I2C_SDA_PIN     GPIO_PIN_9    /* ✔ D10 (CN3-13) */
#define I2C_AF          GPIO_AF6_I2C1
#define I2C_TIMING_100K 0x00303D5Bu   /* SYSCLK 16 MHz, 표준 모드. CubeMX로 재확인 권장 */

/* 아날로그 상수 (docs/hw/phase1_circuit.md) */
#define RTD_RREF_OHM    3240.0f       /* 0.1 %, 10 ppm/℃ */

/* 플래시 설정 저장: 마지막 2페이지 (platformio.ini에서 코드 영역을 60 KB로 제한) */
#define STORAGE_PAGES   2u

#endif
