#ifndef BSP_H
#define BSP_H

/* STM32F4DISCOVERY (STM32F407VGT6, MB997) — 개발 환경 시험용 포트.
 * 보드에 이미 붙은 주변장치(가속도계 SPI1, 오디오 DAC I2S3, USB OTG PA9-12, 마이크 PB10/PC3)를 피해서 배치.
 * 근거: UM1472 (Discovery 사용자 설명서) 핀 할당표. 실기에서 한 번 더 확인할 것. */

#include "stm32f4xx_hal.h"

/* Modbus UART: USART2. F4 USART는 하드웨어 DE·수신 타임아웃이 없어 DE는 GPIO, 프레임 끝은 ms 타이머로 판정 */
#define RS485_PORT      GPIOA
#define RS485_TX_PIN    GPIO_PIN_2    /* PA2 USART2_TX (AF7) — P1 헤더 */
#define RS485_RX_PIN    GPIO_PIN_3    /* PA3 USART2_RX (AF7) — P1 헤더 */
#define RS485_DE_PIN    GPIO_PIN_1    /* PA1 GPIO 출력, High = 송신 */
#define RS485_AF        GPIO_AF7_USART2

/* ADS1220: SPI2 (SPI1은 보드 가속도계가 사용) */
#define ADC_SPI_PORT    GPIOB
#define ADC_SCK_PIN     GPIO_PIN_13   /* PB13 SPI2_SCK (AF5) */
#define ADC_MISO_PIN    GPIO_PIN_14   /* PB14 SPI2_MISO */
#define ADC_MOSI_PIN    GPIO_PIN_15   /* PB15 SPI2_MOSI */
#define ADC_SPI_AF      GPIO_AF5_SPI2
#define ADC_CS_PORT     GPIOB
#define ADC_CS_PIN      GPIO_PIN_12   /* PB12 */
#define ADC_DRDY_PORT   GPIOB
#define ADC_DRDY_PIN    GPIO_PIN_11   /* PB11 */

/* SHT40: I2C1 PB6/PB9 — 보드 오디오 DAC(CS43L22, 주소 0x4A)와 같은 버스. 주소가 달라 공유 가능.
 * 보드에 풀업 저항 있음. DAC는 리셋(PD4 Low)으로 묶어 둔다. */
#define I2C_PORT        GPIOB
#define I2C_SCL_PIN     GPIO_PIN_6
#define I2C_SDA_PIN     GPIO_PIN_9
#define I2C_AF          GPIO_AF4_I2C1
#define AUDIO_RST_PORT  GPIOD
#define AUDIO_RST_PIN   GPIO_PIN_4

/* 보드 LED (PD12 초록, PD13 주황, PD14 빨강, PD15 파랑), 사용자 버튼 PA0 (누르면 High) */
#define LED_PORT        GPIOD
#define LED_GREEN       GPIO_PIN_12   /* 1 Hz 깜빡임 = 메인 루프 동작 */
#define LED_ORANGE      GPIO_PIN_13   /* Modbus 프레임 수신·응답 */
#define LED_RED         GPIO_PIN_14   /* ADC·보드 센서 이상 */
#define LED_BLUE        GPIO_PIN_15   /* 모의 표준액: 꺼짐 pH 7, 켜짐 pH 4, 빠른 깜빡임 pH 10 */
#define BTN_PORT        GPIOA
#define BTN_PIN         GPIO_PIN_0

#define RTD_RREF_OHM    3240.0f

/* 설정 저장: 섹터 10, 11 (각 128 KB). 코드는 platformio.ini에서 768 KB로 제한 */
#define STORAGE_SLOT0_ADDR   0x080C0000u
#define STORAGE_SLOT1_ADDR   0x080E0000u
#define STORAGE_SLOT0_SECTOR FLASH_SECTOR_10
#define STORAGE_SLOT1_SECTOR FLASH_SECTOR_11
#define STORAGE_MAX_LEN      1024u

#endif
