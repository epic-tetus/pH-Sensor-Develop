/* USART1 RS485: 하드웨어 DE, 수신 타임아웃(RTO)으로 3.5문자 무신호 감지 → 프레임 완료 */
#include "rs485.h"

#include <string.h>

#include "bsp.h"

static UART_HandleTypeDef huart1;

static volatile uint8_t rx_buf[RS485_FRAME_MAX];
static volatile uint16_t rx_len;
static volatile bool rx_ready;
static volatile bool rx_overflow;

static const uint32_t baud_tbl[4] = {4800, 9600, 19200, 38400};

static uint32_t rto_bits(uint32_t baud)
{
    /* Modbus: 19200 bps 이하는 3.5문자(11비트/문자), 그 이상은 1.75 ms 고정 */
    if (baud <= 19200u) return 39u;
    return (1750u * baud + 999999u) / 1000000u;
}

void rs485_init_pins(void)
{
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_USART1_CLK_ENABLE();
    GPIO_InitTypeDef g = {0};
    g.Pin = RS485_TX_PIN | RS485_RX_PIN | RS485_DE_PIN;
    g.Mode = GPIO_MODE_AF_PP;
    g.Pull = GPIO_NOPULL;
    g.Speed = GPIO_SPEED_FREQ_LOW;
    g.Alternate = RS485_AF;
    HAL_GPIO_Init(GPIOA, &g);
    /* RX는 풀업 (절연기 출력이 고임피던스일 때 대비) */
    g.Pin = RS485_RX_PIN;
    g.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(GPIOA, &g);
}

bool rs485_config(uint16_t baud_enum, uint16_t parity_enum)
{
    HAL_NVIC_DisableIRQ(USART1_IRQn);
    HAL_UART_DeInit(&huart1);

    uint32_t baud = baud_tbl[baud_enum & 3u];
    huart1.Instance = USART1;
    huart1.Init.BaudRate = baud;
    huart1.Init.Mode = UART_MODE_TX_RX;
    huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    huart1.Init.OverSampling = UART_OVERSAMPLING_16;
    huart1.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
    huart1.Init.ClockPrescaler = UART_PRESCALER_DIV1;
    huart1.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
    switch (parity_enum) {
    case 1: /* 8E1: 패리티 포함 9비트 */
        huart1.Init.WordLength = UART_WORDLENGTH_9B;
        huart1.Init.Parity = UART_PARITY_EVEN;
        huart1.Init.StopBits = UART_STOPBITS_1;
        break;
    case 2: /* 8O1 */
        huart1.Init.WordLength = UART_WORDLENGTH_9B;
        huart1.Init.Parity = UART_PARITY_ODD;
        huart1.Init.StopBits = UART_STOPBITS_1;
        break;
    case 3: /* 8N2 */
        huart1.Init.WordLength = UART_WORDLENGTH_8B;
        huart1.Init.Parity = UART_PARITY_NONE;
        huart1.Init.StopBits = UART_STOPBITS_2;
        break;
    default: /* 8N1 */
        huart1.Init.WordLength = UART_WORDLENGTH_8B;
        huart1.Init.Parity = UART_PARITY_NONE;
        huart1.Init.StopBits = UART_STOPBITS_1;
        break;
    }
    /* DE 극성 High, 송신 전후 보호시간 16/16 비트(최대 31) */
    if (HAL_RS485Ex_Init(&huart1, UART_DE_POLARITY_HIGH, 16, 16) != HAL_OK) {
        return false;
    }
    HAL_UART_ReceiverTimeout_Config(&huart1, rto_bits(baud));
    HAL_UART_EnableReceiverTimeout(&huart1);

    rx_len = 0;
    rx_ready = false;
    rx_overflow = false;
    __HAL_UART_CLEAR_FLAG(&huart1, UART_CLEAR_RTOF | UART_CLEAR_OREF | UART_CLEAR_FEF | UART_CLEAR_PEF | UART_CLEAR_NEF);
    SET_BIT(USART1->CR1, USART_CR1_RXNEIE_RXFNEIE | USART_CR1_RTOIE);
    HAL_NVIC_SetPriority(USART1_IRQn, 1, 0);
    HAL_NVIC_EnableIRQ(USART1_IRQn);
    return true;
}

void USART1_IRQHandler(void)
{
    uint32_t isr = USART1->ISR;
    if (isr & (USART_ISR_ORE | USART_ISR_FE | USART_ISR_PE | USART_ISR_NE)) {
        USART1->ICR = USART_ICR_ORECF | USART_ICR_FECF | USART_ICR_PECF | USART_ICR_NECF;
        rx_overflow = true; /* 이 프레임은 CRC로도 걸러지지만 확실히 버린다 */
    }
    while (USART1->ISR & USART_ISR_RXNE_RXFNE) {
        uint8_t b = (uint8_t)(USART1->RDR & 0xFFu);
        if (!rx_ready) {
            if (rx_len < RS485_FRAME_MAX) {
                rx_buf[rx_len++] = b;
            } else {
                rx_overflow = true;
            }
        }
    }
    if (isr & USART_ISR_RTOF) {
        USART1->ICR = USART_ICR_RTOCF;
        if (!rx_ready && rx_len > 0) {
            if (rx_overflow) {
                rx_len = 0;
                rx_overflow = false;
            } else {
                rx_ready = true;
            }
        }
    }
}

size_t rs485_take_frame(uint8_t *out)
{
    if (!rx_ready) return 0;
    size_t n = rx_len;
    memcpy(out, (const void *)rx_buf, n);
    rx_len = 0;
    rx_ready = false;
    return n;
}

void rs485_send(const uint8_t *d, size_t n)
{
    CLEAR_BIT(USART1->CR1, USART_CR1_RE); /* 자기 송신 에코 무시 */
    for (size_t i = 0; i < n; i++) {
        while (!(USART1->ISR & USART_ISR_TXE_TXFNF)) {
        }
        USART1->TDR = d[i];
    }
    while (!(USART1->ISR & USART_ISR_TC)) {
    }
    SET_BIT(USART1->CR1, USART_CR1_RE);
}
