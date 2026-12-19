/* STM32G0 포트: 클럭·주변장치 초기화, ADS1220 비차단 샘플러, SHT40, 플래시 저장, 메인 루프.
 * 코어(core/)와는 hal.h 와 app_* 함수로만 연결된다. */

#include <math.h>
#include <string.h>

#include "ads1220.h"
#include "app.h"
#include "bsp.h"
#include "crc.h"
#include "hal.h"
#include "rs485.h"
#include "settings.h"
#include "sht40.h"

static app_t app;
static SPI_HandleTypeDef hspi1;
static I2C_HandleTypeDef hi2c1;
static IWDG_HandleTypeDef hiwdg;

/* ---------- hal.h 구현 ---------- */

uint32_t hal_millis(void) { return HAL_GetTick(); }

static uint32_t storage_addr(int slot)
{
    uint32_t end = FLASH_BASE + FLASH_SIZE;
    return end - (uint32_t)(STORAGE_PAGES - (uint32_t)slot) * FLASH_PAGE_SIZE;
}

bool hal_storage_read(int slot, void *buf, uint32_t len)
{
    if (slot < 0 || slot > 1 || len > FLASH_PAGE_SIZE) return false;
    memcpy(buf, (const void *)storage_addr(slot), len);
    return true;
}

bool hal_storage_write(int slot, const void *buf, uint32_t len)
{
    if (slot < 0 || slot > 1 || len > FLASH_PAGE_SIZE || (len % 8u) != 0) return false;
    uint32_t addr = storage_addr(slot);
    bool ok = true;
    HAL_FLASH_Unlock();
    FLASH_EraseInitTypeDef e = {0};
    e.TypeErase = FLASH_TYPEERASE_PAGES;
#if defined(FLASH_DBANK_SUPPORT)
    e.Banks = FLASH_BANK_1;
#endif
    e.Page = (addr - FLASH_BASE) / FLASH_PAGE_SIZE;
    e.NbPages = 1;
    uint32_t err = 0;
    if (HAL_FLASHEx_Erase(&e, &err) != HAL_OK) ok = false;
    const uint8_t *p = (const uint8_t *)buf;
    for (uint32_t i = 0; ok && i < len; i += 8) {
        uint64_t dw;
        memcpy(&dw, p + i, 8);
        if (HAL_FLASH_Program(FLASH_TYPEPROGRAM_DOUBLEWORD, addr + i, dw) != HAL_OK) ok = false;
    }
    HAL_FLASH_Lock();
    return ok && memcmp((const void *)addr, buf, len) == 0;
}

void hal_uart_config(uint16_t baud_enum, uint16_t parity_enum) { rs485_config(baud_enum, parity_enum); }

void hal_reboot(void) { NVIC_SystemReset(); }

/* ---------- 클럭 ---------- */

static void clock_init(void)
{
    RCC_OscInitTypeDef osc = {0};
    osc.OscillatorType = RCC_OSCILLATORTYPE_HSI | RCC_OSCILLATORTYPE_LSI;
    osc.HSIState = RCC_HSI_ON;
    osc.HSIDiv = RCC_HSI_DIV1;
    osc.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
    osc.LSIState = RCC_LSI_ON;
    osc.PLL.PLLState = RCC_PLL_NONE;
    HAL_RCC_OscConfig(&osc);

    RCC_ClkInitTypeDef clk = {0};
    clk.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_PCLK1;
    clk.SYSCLKSource = RCC_SYSCLKSOURCE_HSI; /* 16 MHz: 측정 주기 1 s에 충분, 저전력 */
    clk.AHBCLKDivider = RCC_SYSCLK_DIV1;
    clk.APB1CLKDivider = RCC_HCLK_DIV1;
    HAL_RCC_ClockConfig(&clk, FLASH_LATENCY_0);
}

void SysTick_Handler(void) { HAL_IncTick(); }

/* ---------- ADS1220 (SPI1) ---------- */

static void adc_cs(bool active) { HAL_GPIO_WritePin(ADC_CS_PORT, ADC_CS_PIN, active ? GPIO_PIN_RESET : GPIO_PIN_SET); }

static uint8_t adc_xfer(uint8_t b)
{
    uint8_t r = 0xFF;
    HAL_SPI_TransmitReceive(&hspi1, &b, &r, 1, 10);
    return r;
}

static bool adc_drdy(void) { return HAL_GPIO_ReadPin(ADC_DRDY_PORT, ADC_DRDY_PIN) == GPIO_PIN_RESET; }

static void delay_ms(uint32_t ms) { HAL_Delay(ms); }

static const ads1220_io_t adc_io = {adc_cs, adc_xfer, adc_drdy, delay_ms};

static void spi_init(void)
{
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_SPI1_CLK_ENABLE();
    GPIO_InitTypeDef g = {0};
    g.Pin = ADC_SCK_PIN | ADC_MISO_PIN | ADC_MOSI_PIN;
    g.Mode = GPIO_MODE_AF_PP;
    g.Pull = GPIO_NOPULL;
    g.Speed = GPIO_SPEED_FREQ_LOW;
    g.Alternate = ADC_SPI_AF;
    HAL_GPIO_Init(ADC_SPI_PORT, &g);

    HAL_GPIO_WritePin(ADC_CS_PORT, ADC_CS_PIN, GPIO_PIN_SET);
    g.Pin = ADC_CS_PIN;
    g.Mode = GPIO_MODE_OUTPUT_PP;
    g.Alternate = 0;
    HAL_GPIO_Init(ADC_CS_PORT, &g);

    g.Pin = ADC_DRDY_PIN;
    g.Mode = GPIO_MODE_INPUT;
    g.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(ADC_DRDY_PORT, &g);

    hspi1.Instance = SPI1;
    hspi1.Init.Mode = SPI_MODE_MASTER;
    hspi1.Init.Direction = SPI_DIRECTION_2LINES;
    hspi1.Init.DataSize = SPI_DATASIZE_8BIT;
    hspi1.Init.CLKPolarity = SPI_POLARITY_LOW;  /* ADS1220: 모드 1 */
    hspi1.Init.CLKPhase = SPI_PHASE_2EDGE;
    hspi1.Init.NSS = SPI_NSS_SOFT;
    hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_16; /* 1 MHz */
    hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;
    hspi1.Init.TIMode = SPI_TIMODE_DISABLE;
    hspi1.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
    hspi1.Init.NSSPMode = SPI_NSS_PULSE_DISABLE;
    HAL_SPI_Init(&hspi1);
}

/* 비차단 샘플러: 1초마다 pH 8회 평균 + 측온저항 1회, 60초마다 AVDD 자가진단 */
enum { S_IDLE, S_PH, S_RTD, S_AVDD };
static struct {
    int state;
    bool ok_init;
    uint32_t sec_start, conv_start, last_avdd, last_init_try;
    int n;
    int64_t acc;
    bool sat;
    float mv;
} smp;

#define PH_AVG 8
#define CONV_TIMEOUT_MS 200u

static void sampler_fail(void)
{
    app_set_adc_fault(&app, true);
    smp.ok_init = false;
    smp.state = S_IDLE;
}

static void sampler_start(int state)
{
    static const ads1220_cfg_t c_ph = ADS1220_CFG_PH, c_pt1000 = ADS1220_CFG_PT1000, c_pt100 = ADS1220_CFG_PT100,
                               c_avdd = ADS1220_CFG_AVDD;
    const ads1220_cfg_t *c = &c_ph;
    if (state == S_RTD) c = (app.g[G_TEMP_SENSOR] == 1) ? &c_pt100 : &c_pt1000;
    if (state == S_AVDD) c = &c_avdd;
    ads1220_start(&adc_io, c);
    smp.state = state;
    smp.conv_start = HAL_GetTick();
}

static void sampler_poll(void)
{
    uint32_t now = HAL_GetTick();
    if (!smp.ok_init) {
        if (now - smp.last_init_try >= 5000u || smp.last_init_try == 0) {
            static const ads1220_cfg_t c_ph = ADS1220_CFG_PH;
            smp.last_init_try = now | 1u;
            smp.ok_init = ads1220_init(&adc_io, &c_ph);
            app_set_adc_fault(&app, !smp.ok_init);
            if (!smp.ok_init) app_on_sample(&app, false, NAN, NAN);
        }
        return;
    }
    switch (smp.state) {
    case S_IDLE:
        if (now - smp.sec_start >= 1000u) {
            smp.sec_start = now;
            smp.n = 0;
            smp.acc = 0;
            smp.sat = false;
            sampler_start(S_PH);
        }
        break;
    case S_PH:
    case S_RTD:
    case S_AVDD:
        if (!ads1220_ready(&adc_io)) {
            if (now - smp.conv_start > CONV_TIMEOUT_MS) sampler_fail();
            break;
        }
        {
            int32_t code = ads1220_read(&adc_io);
            if (smp.state == S_PH) {
                if (ads1220_saturated(code)) smp.sat = true;
                smp.acc += code;
                if (++smp.n < PH_AVG) {
                    sampler_start(S_PH);
                } else {
                    smp.mv = ads1220_volts((int32_t)(smp.acc / PH_AVG), ADS1220_VREF_INT, 2) * 1000.0f;
                    sampler_start(S_RTD);
                }
            } else if (smp.state == S_RTD) {
                int gain = (app.g[G_TEMP_SENSOR] == 1) ? 16 : 2;
                float r = ads1220_saturated(code) ? NAN : ads1220_ratio_ohm(code, RTD_RREF_OHM, gain);
                app_set_adc_fault(&app, smp.sat); /* 포화 = 입력 개방 또는 회로 이상 */
                app_on_sample(&app, !smp.sat, smp.mv, r);
                if (now - smp.last_avdd >= 60000u || smp.last_avdd == 0) {
                    sampler_start(S_AVDD);
                } else {
                    smp.state = S_IDLE;
                }
            } else {
                float v = ads1220_volts(code, ADS1220_VREF_INT, 1) * 4.0f;
                app_on_supply(&app, true, v);
                smp.last_avdd = now | 1u;
                smp.state = S_IDLE;
            }
        }
        break;
    default:
        smp.state = S_IDLE;
        break;
    }
}

/* ---------- SHT40 (I2C1) ---------- */

static bool i2c_wr(uint8_t a, const uint8_t *d, size_t n)
{
    return HAL_I2C_Master_Transmit(&hi2c1, (uint16_t)(a << 1), (uint8_t *)d, (uint16_t)n, 20) == HAL_OK;
}

static bool i2c_rd(uint8_t a, uint8_t *d, size_t n)
{
    return HAL_I2C_Master_Receive(&hi2c1, (uint16_t)(a << 1), d, (uint16_t)n, 20) == HAL_OK;
}

static const sht40_io_t sht_io = {i2c_wr, i2c_rd, delay_ms};

static void i2c_init(void)
{
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_I2C1_CLK_ENABLE();
    GPIO_InitTypeDef g = {0};
    g.Pin = I2C_SCL_PIN | I2C_SDA_PIN;
    g.Mode = GPIO_MODE_AF_OD;
    g.Pull = GPIO_NOPULL; /* 보드에 4.7 kΩ 풀업 */
    g.Speed = GPIO_SPEED_FREQ_LOW;
    g.Alternate = I2C_AF;
    HAL_GPIO_Init(I2C_PORT, &g);

    hi2c1.Instance = I2C1;
    hi2c1.Init.Timing = I2C_TIMING_100K;
    hi2c1.Init.OwnAddress1 = 0;
    hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
    hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
    hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
    hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
    HAL_I2C_Init(&hi2c1);
}

/* ---------- 기타 ---------- */

static uint16_t reset_reason(void)
{
    uint32_t csr = RCC->CSR;
    uint16_t r = 5;
    if (csr & RCC_CSR_IWDGRSTF) r = 1;
    else if (csr & RCC_CSR_SFTRSTF) r = 3;
    else if (csr & RCC_CSR_PWRRSTF) r = 0; /* G0은 POR/BOR 구분 플래그가 없음 */
    else if (csr & RCC_CSR_PINRSTF) r = 5;
    SET_BIT(RCC->CSR, RCC_CSR_RMVF);
    return r;
}

static void device_serial(char out[16])
{
    static const char hex[] = "0123456789ABCDEF";
    uint32_t uid[3] = {HAL_GetUIDw0(), HAL_GetUIDw1(), HAL_GetUIDw2()};
    uint32_t h = crc32_calc(uid, sizeof(uid));
    out[0] = 'P';
    out[1] = 'H';
    for (int i = 0; i < 8; i++) out[2 + i] = hex[(h >> (28 - 4 * i)) & 0xF];
    for (int i = 0; i < 6; i++) out[10 + i] = hex[(uid[0] >> (20 - 4 * i)) & 0xF];
}

static void watchdog_init(void)
{
    hiwdg.Instance = IWDG;
    hiwdg.Init.Prescaler = IWDG_PRESCALER_32; /* LSI 32 kHz / 32 = 1 kHz */
    hiwdg.Init.Window = IWDG_WINDOW_DISABLE;
    hiwdg.Init.Reload = 4000;                 /* 약 4 s */
    HAL_IWDG_Init(&hiwdg);
}

int main(void)
{
    HAL_Init();
    clock_init();
    uint16_t rr = reset_reason();

    rs485_init_pins();
    spi_init();
    i2c_init();

    app_init_t init;
    device_serial(init.device_sn);
    init.reset_reason = rr;
    app_init(&app, &init);
    rs485_config(app.g[G_BAUD], app.g[G_PARITY]);
    watchdog_init();

    uint8_t req[RS485_FRAME_MAX], resp[MB_RESP_MAX];
    uint32_t last_board = 0;

    for (;;) {
        size_t n = rs485_take_frame(req);
        if (n) {
            size_t r = app_handle_frame(&app, req, n, resp, sizeof(resp));
            if (r) {
                rs485_send(resp, r);
                app_after_tx(&app);
            }
        }

        sampler_poll();

        uint32_t now = HAL_GetTick();
        if (now - last_board >= 10000u || last_board == 0) {
            float t, h;
            bool ok = sht40_measure(&sht_io, &t, &h);
            app_on_board(&app, ok, t, h);
            last_board = now | 1u;
        }

        app_tick(&app);
        HAL_IWDG_Refresh(&hiwdg);
    }
}
