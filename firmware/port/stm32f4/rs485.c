/* USART2 Modbus RTU (F4용).
 * F4 USART에는 하드웨어 DE와 수신 타임아웃(RTO)이 없다:
 *  - DE: GPIO로 송신 전 High, 마지막 비트(TC) 후 Low
 *  - 프레임 끝: 마지막 바이트 이후 3.5문자 시간이 지났는지 1 ms 틱으로 판정 (1 ms 여유를 더함) */
#include "rs485.h"

#include <string.h>

#include "bsp.h"

static UART_HandleTypeDef huart2;

static volatile uint8_t rx_buf[RS485_FRAME_MAX];
static volatile uint16_t rx_len;
static volatile uint32_t rx_last_ms;
static volatile bool rx_bad;
static uint32_t gap_ms = 5;

static const uint32_t baud_tbl[4] = {4800, 9600, 19200, 38400};

void rs485_init_pins(void)
{
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_USART2_CLK_ENABLE();
    GPIO_InitTypeDef g = {0};
    g.Pin = RS485_TX_PIN | RS485_RX_PIN;
    g.Mode = GPIO_MODE_AF_PP;
    g.Pull = GPIO_PULLUP;
    g.Speed = GPIO_SPEED_FREQ_LOW;
    g.Alternate = RS485_AF;
    HAL_GPIO_Init(RS485_PORT, &g);

    HAL_GPIO_WritePin(RS485_PORT, RS485_DE_PIN, GPIO_PIN_RESET);
    g.Pin = RS485_DE_PIN;
    g.Mode = GPIO_MODE_OUTPUT_PP;
    g.Pull = GPIO_PULLDOWN;
    g.Alternate = 0;
    HAL_GPIO_Init(RS485_PORT, &g);
}

bool rs485_config(uint16_t baud_enum, uint16_t parity_enum)
{
    HAL_NVIC_DisableIRQ(USART2_IRQn);
    HAL_UART_DeInit(&huart2);

    uint32_t baud = baud_tbl[baud_enum & 3u];
    huart2.Instance = USART2;
    huart2.Init.BaudRate = baud;
    huart2.Init.Mode = UART_MODE_TX_RX;
    huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    huart2.Init.OverSampling = UART_OVERSAMPLING_16;
    switch (parity_enum) {
    case 1:
        huart2.Init.WordLength = UART_WORDLENGTH_9B;
        huart2.Init.Parity = UART_PARITY_EVEN;
        huart2.Init.StopBits = UART_STOPBITS_1;
        break;
    case 2:
        huart2.Init.WordLength = UART_WORDLENGTH_9B;
        huart2.Init.Parity = UART_PARITY_ODD;
        huart2.Init.StopBits = UART_STOPBITS_1;
        break;
    case 3:
        huart2.Init.WordLength = UART_WORDLENGTH_8B;
        huart2.Init.Parity = UART_PARITY_NONE;
        huart2.Init.StopBits = UART_STOPBITS_2;
        break;
    default:
        huart2.Init.WordLength = UART_WORDLENGTH_8B;
        huart2.Init.Parity = UART_PARITY_NONE;
        huart2.Init.StopBits = UART_STOPBITS_1;
        break;
    }
    if (HAL_UART_Init(&huart2) != HAL_OK) return false;

    /* 3.5문자 = 38.5비트 시간(11비트/문자). 19200 bps 초과는 Modbus 규격대로 1.75 ms 고정 */
    if (baud <= 19200u) {
        gap_ms = (38500u + baud - 1u) / baud + 1u;
    } else {
        gap_ms = 3u;
    }

    rx_len = 0;
    rx_bad = false;
    (void)USART2->SR;
    (void)USART2->DR;
    SET_BIT(USART2->CR1, USART_CR1_RXNEIE);
    HAL_NVIC_SetPriority(USART2_IRQn, 1, 0);
    HAL_NVIC_EnableIRQ(USART2_IRQn);
    return true;
}

void USART2_IRQHandler(void)
{
    uint32_t sr = USART2->SR;
    if (sr & (USART_SR_RXNE | USART_SR_ORE | USART_SR_FE | USART_SR_PE | USART_SR_NE)) {
        uint8_t b = (uint8_t)(USART2->DR & 0xFFu); /* SR 읽고 DR 읽으면 오류 플래그도 지워짐 */
        rx_last_ms = HAL_GetTick();
        if (sr & (USART_SR_ORE | USART_SR_FE | USART_SR_PE | USART_SR_NE)) {
            rx_bad = true;
        } else if (rx_len < RS485_FRAME_MAX) {
            rx_buf[rx_len++] = b;
        } else {
            rx_bad = true;
        }
    }
}

size_t rs485_take_frame(uint8_t *out)
{
    size_t n = 0;
    __disable_irq();
    if ((rx_len > 0 || rx_bad) && (HAL_GetTick() - rx_last_ms) >= gap_ms) {
        if (!rx_bad) {
            n = rx_len;
            memcpy(out, (const void *)rx_buf, n);
        }
        rx_len = 0;
        rx_bad = false;
    }
    __enable_irq();
    return n;
}

void rs485_send(const uint8_t *d, size_t n)
{
    CLEAR_BIT(USART2->CR1, USART_CR1_RE); /* 자기 송신 에코 무시 */
    HAL_GPIO_WritePin(RS485_PORT, RS485_DE_PIN, GPIO_PIN_SET);
    for (size_t i = 0; i < n; i++) {
        while (!(USART2->SR & USART_SR_TXE)) {
        }
        USART2->DR = d[i];
    }
    while (!(USART2->SR & USART_SR_TC)) {
    }
    HAL_GPIO_WritePin(RS485_PORT, RS485_DE_PIN, GPIO_PIN_RESET);
    SET_BIT(USART2->CR1, USART_CR1_RE);
}
