/* STM32F4DISCOVERY 포트 — 개발 환경(빌드·업로드·디버깅·Modbus) 시험용.
 * 코어(core/)와 드라이버는 G0 포트와 같은 코드를 그대로 쓴다.
 *
 * SIM_SENSOR=1 (기본 env disco_f407vg): ADS1220·SHT40 없이 가상 전극 값을 넣는다.
 *   사용자 버튼(파란 버튼)으로 가상 표준액 pH 7 → 4 → 10 → 7 순환. 3점 교정까지 Modbus로 시험 가능.
 * SIM_SENSOR=0 (env disco_f407vg_hw): 실제 ADS1220(SPI2)·SHT40(I2C1)을 읽는다. */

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

#ifndef SIM_SENSOR
#define SIM_SENSOR 0
#endif

static app_t app;
static IWDG_HandleTypeDef hiwdg;
static I2C_HandleTypeDef hi2c1;
#if !SIM_SENSOR
static SPI_HandleTypeDef hspi2;
#endif

/* ---------- hal.h 구현 ---------- */

uint32_t hal_millis(void) { return HAL_GetTick(); }

static const uint32_t slot_addr[2] = {STORAGE_SLOT0_ADDR, STORAGE_SLOT1_ADDR};
static const uint32_t slot_sector[2] = {STORAGE_SLOT0_SECTOR, STORAGE_SLOT1_SECTOR};

bool hal_storage_read(int slot, void *buf, uint32_t len)
{
    if (slot < 0 || slot > 1 || len > STORAGE_MAX_LEN) return false;
    memcpy(buf, (const void *)slot_addr[slot], len);
    return true;
}

bool hal_storage_write(int slot, const void *buf, uint32_t len)
{
    if (slot < 0 || slot > 1 || len > STORAGE_MAX_LEN || (len % 4u) != 0) return false;
    uint32_t addr = slot_addr[slot];
    bool ok = true;
    HAL_IWDG_Refresh(&hiwdg); /* 128 KB 섹터 지우기는 1–2 s 걸림 */
    HAL_FLASH_Unlock();
    __HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_EOP | FLASH_FLAG_OPERR | FLASH_FLAG_WRPERR | FLASH_FLAG_PGAERR |
                           FLASH_FLAG_PGPERR | FLASH_FLAG_PGSERR);
    FLASH_EraseInitTypeDef e = {0};
    e.TypeErase = FLASH_TYPEERASE_SECTORS;
    e.Sector = slot_sector[slot];
    e.NbSectors = 1;
    e.VoltageRange = FLASH_VOLTAGE_RANGE_3;
    uint32_t err = 0;
    if (HAL_FLASHEx_Erase(&e, &err) != HAL_OK) ok = false;
    const uint8_t *p = (const uint8_t *)buf;
    for (uint32_t i = 0; ok && i < len; i += 4) {
        uint32_t w;
        memcpy(&w, p + i, 4);
        if (HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, addr + i, w) != HAL_OK) ok = false;
    }
    HAL_FLASH_Lock();
    HAL_IWDG_Refresh(&hiwdg);
    return ok && memcmp((const void *)addr, buf, len) == 0;
}

void hal_uart_config(uint16_t baud_enum, uint16_t parity_enum) { rs485_config(baud_enum, parity_enum); }

void hal_reboot(void) { NVIC_SystemReset(); }

/* ---------- 클럭: HSE 8 MHz → PLL 168 MHz (실패 시 HSI 16 MHz → 168 MHz) ---------- */

static void clock_init(void)
{
    __HAL_RCC_PWR_CLK_ENABLE();
    __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

    RCC_OscInitTypeDef osc = {0};
    osc.OscillatorType = RCC_OSCILLATORTYPE_HSE | RCC_OSCILLATORTYPE_LSI;
    osc.HSEState = RCC_HSE_ON;
    osc.LSIState = RCC_LSI_ON;
    osc.PLL.PLLState = RCC_PLL_ON;
    osc.PLL.PLLSource = RCC_PLLSOURCE_HSE;
    osc.PLL.PLLM = 8;
    osc.PLL.PLLN = 336;
    osc.PLL.PLLP = RCC_PLLP_DIV2;
    osc.PLL.PLLQ = 7;
    if (HAL_RCC_OscConfig(&osc) != HAL_OK) {
        osc.OscillatorType = RCC_OSCILLATORTYPE_HSI | RCC_OSCILLATORTYPE_LSI;
        osc.HSEState = RCC_HSE_OFF;
        osc.HSIState = RCC_HSI_ON;
        osc.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
        osc.PLL.PLLSource = RCC_PLLSOURCE_HSI;
        osc.PLL.PLLM = 16;
        HAL_RCC_OscConfig(&osc);
    }

    RCC_ClkInitTypeDef clk = {0};
    clk.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    clk.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    clk.AHBCLKDivider = RCC_SYSCLK_DIV1;
    clk.APB1CLKDivider = RCC_HCLK_DIV4; /* 42 MHz */
    clk.APB2CLKDivider = RCC_HCLK_DIV2; /* 84 MHz */
    HAL_RCC_ClockConfig(&clk, FLASH_LATENCY_5);
}

void SysTick_Handler(void) { HAL_IncTick(); }

/* ---------- LED·버튼 ---------- */

static void board_io_init(void)
{
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOD_CLK_ENABLE();
    GPIO_InitTypeDef g = {0};
    g.Pin = LED_GREEN | LED_ORANGE | LED_RED | LED_BLUE | AUDIO_RST_PIN;
    g.Mode = GPIO_MODE_OUTPUT_PP;
    g.Pull = GPIO_NOPULL;
    g.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(LED_PORT, &g); /* AUDIO_RST(PD4)도 GPIOD: Low = 오디오 DAC 리셋 유지 */
    HAL_GPIO_WritePin(LED_PORT, g.Pin, GPIO_PIN_RESET);

    g.Pin = BTN_PIN;
    g.Mode = GPIO_MODE_INPUT;
    g.Pull = GPIO_NOPULL; /* 보드에 풀다운 있음 */
    HAL_GPIO_Init(BTN_PORT, &g);
}

static void led(uint16_t pin, bool on) { HAL_GPIO_WritePin(LED_PORT, pin, on ? GPIO_PIN_SET : GPIO_PIN_RESET); }

/* ---------- SHT40 (I2C1, 오디오 DAC와 버스 공유) ---------- */

static void delay_ms(uint32_t ms) { HAL_Delay(ms); }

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
    g.Pull = GPIO_NOPULL;
    g.Speed = GPIO_SPEED_FREQ_LOW;
    g.Alternate = I2C_AF;
    HAL_GPIO_Init(I2C_PORT, &g);

    hi2c1.Instance = I2C1;
    hi2c1.Init.ClockSpeed = 100000;
    hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;
    hi2c1.Init.OwnAddress1 = 0;
    hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
    hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
    hi2c1.Init.OwnAddress2 = 0;
    hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
    hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
    HAL_I2C_Init(&hi2c1);
}

#if SIM_SENSOR
/* ---------- 가상 전극 ---------- */
/* 약간 어긋난 전극을 흉내: 오프셋 +8 mV, 기울기 97 %. 교정하면 이 값이 E블록에 잡혀야 한다. */
#define SIM_E0_MV    8.0f
#define SIM_SLOPE    0.97f
#define SIM_RTD_OHM  1097.35f /* PT1000 25.0 ℃ */

/* 기본 표준액 세트(0x0510 = 0: 4.01 / 7.00 / 10.01)와 맞춤 */
static const float sim_ph_tbl[3] = {7.00f, 4.01f, 10.01f};
static int sim_idx;
static uint32_t sim_rng = 12345u;

static float sim_noise_mv(void)
{
    sim_rng = sim_rng * 1664525u + 1013904223u;
    return ((float)(sim_rng >> 8) / 16777216.0f - 0.5f) * 0.1f; /* ±0.05 mV */
}

static void sampler_poll(void)
{
    static uint32_t last, last_supply;
    uint32_t now = HAL_GetTick();
    if (now - last < 1000u && last != 0) return;
    last = now | 1u;
    float mv = SIM_E0_MV - SIM_SLOPE * 59.16f * (sim_ph_tbl[sim_idx] - 7.0f) + sim_noise_mv();
    app_set_adc_fault(&app, false);
    app_on_sample(&app, true, mv, SIM_RTD_OHM);
    if (now - last_supply >= 60000u || last_supply == 0) {
        app_on_supply(&app, true, 3.30f);
        last_supply = now | 1u;
    }
}

static void button_poll(void)
{
    static bool prev;
    static uint32_t t_change;
    bool now_pressed = HAL_GPIO_ReadPin(BTN_PORT, BTN_PIN) == GPIO_PIN_SET;
    uint32_t now = HAL_GetTick();
    if (now_pressed != prev && now - t_change > 50u) {
        t_change = now;
        prev = now_pressed;
        if (now_pressed) sim_idx = (sim_idx + 1) % 3;
    }
}

static void blue_led_update(uint32_t now)
{
    if (sim_idx == 0) led(LED_BLUE, false);
    else if (sim_idx == 1) led(LED_BLUE, true);
    else led(LED_BLUE, (now / 125u) & 1u);
}

static bool adc_fault_now(void) { return false; }

#else
/* ---------- 실제 ADS1220 (SPI2) ---------- */

static void adc_cs(bool active) { HAL_GPIO_WritePin(ADC_CS_PORT, ADC_CS_PIN, active ? GPIO_PIN_RESET : GPIO_PIN_SET); }

static uint8_t adc_xfer(uint8_t b)
{
    uint8_t r = 0xFF;
    HAL_SPI_TransmitReceive(&hspi2, &b, &r, 1, 10);
    return r;
}

static bool adc_drdy(void) { return HAL_GPIO_ReadPin(ADC_DRDY_PORT, ADC_DRDY_PIN) == GPIO_PIN_RESET; }

static const ads1220_io_t adc_io = {adc_cs, adc_xfer, adc_drdy, delay_ms};

static void spi_init(void)
{
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_SPI2_CLK_ENABLE();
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

    hspi2.Instance = SPI2;
    hspi2.Init.Mode = SPI_MODE_MASTER;
    hspi2.Init.Direction = SPI_DIRECTION_2LINES;
    hspi2.Init.DataSize = SPI_DATASIZE_8BIT;
    hspi2.Init.CLKPolarity = SPI_POLARITY_LOW; /* ADS1220: 모드 1 */
    hspi2.Init.CLKPhase = SPI_PHASE_2EDGE;
    hspi2.Init.NSS = SPI_NSS_SOFT;
    hspi2.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_64; /* 42 MHz / 64 ≈ 656 kHz */
    hspi2.Init.FirstBit = SPI_FIRSTBIT_MSB;
    hspi2.Init.TIMode = SPI_TIMODE_DISABLE;
    hspi2.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
    HAL_SPI_Init(&hspi2);
}

/* G0 포트와 같은 비차단 샘플러: 1초마다 pH 8회 평균 + 측온저항 1회, 60초마다 AVDD */
enum { S_IDLE, S_PH, S_RTD, S_AVDD };
static struct {
    int state;
    bool ok_init, fault;
    uint32_t sec_start, conv_start, last_avdd, last_init_try;
    int n;
    int64_t acc;
    bool sat;
    float mv;
} smp;

#define PH_AVG 8
#define CONV_TIMEOUT_MS 200u

static void set_fault(bool f)
{
    smp.fault = f;
    app_set_adc_fault(&app, f);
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
            set_fault(!smp.ok_init);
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
            if (now - smp.conv_start > CONV_TIMEOUT_MS) {
                set_fault(true);
                smp.ok_init = false;
                smp.state = S_IDLE;
            }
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
                set_fault(smp.sat);
                app_on_sample(&app, !smp.sat, smp.mv, r);
                if (now - smp.last_avdd >= 60000u || smp.last_avdd == 0) {
                    sampler_start(S_AVDD);
                } else {
                    smp.state = S_IDLE;
                }
            } else {
                app_on_supply(&app, true, ads1220_volts(code, ADS1220_VREF_INT, 1) * 4.0f);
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

static void button_poll(void) {}
static void blue_led_update(uint32_t now) { (void)now; }
static bool adc_fault_now(void) { return smp.fault; }
#endif

/* ---------- 기타 ---------- */

static uint16_t reset_reason(void)
{
    uint32_t csr = RCC->CSR;
    uint16_t r = 5;
    if (csr & RCC_CSR_IWDGRSTF) r = 1;
    else if (csr & RCC_CSR_SFTRSTF) r = 3;
    else if (csr & RCC_CSR_PORRSTF) r = 0; /* 전원 투입 시 BORRSTF도 함께 켜지므로 POR을 먼저 본다 */
    else if (csr & RCC_CSR_BORRSTF) r = 2;
    else if (csr & RCC_CSR_PINRSTF) r = 5;
    SET_BIT(RCC->CSR, RCC_CSR_RMVF);
    return r;
}

static void device_serial(char out[16])
{
    static const char hex[] = "0123456789ABCDEF";
    const uint32_t *u = (const uint32_t *)UID_BASE;
    uint32_t uid[3] = {u[0], u[1], u[2]};
    uint32_t h = crc32_calc(uid, sizeof(uid));
    out[0] = 'P';
    out[1] = 'H';
    for (int i = 0; i < 8; i++) out[2 + i] = hex[(h >> (28 - 4 * i)) & 0xF];
    for (int i = 0; i < 6; i++) out[10 + i] = hex[(uid[0] >> (20 - 4 * i)) & 0xF];
}

static void watchdog_init(void)
{
    hiwdg.Instance = IWDG;
    hiwdg.Init.Prescaler = IWDG_PRESCALER_64; /* LSI 32 kHz / 64 = 500 Hz */
    hiwdg.Init.Reload = 4000;                 /* 약 8 s (플래시 섹터 지우기 여유) */
    HAL_IWDG_Init(&hiwdg);
}

int main(void)
{
    HAL_Init();
    clock_init();
    uint16_t rr = reset_reason();

    board_io_init();
    rs485_init_pins();
    i2c_init();
#if !SIM_SENSOR
    spi_init();
#endif

    app_init_t init;
    device_serial(init.device_sn);
    init.reset_reason = rr;
    app_init(&app, &init);
    rs485_config(app.g[G_BAUD], app.g[G_PARITY]);
    watchdog_init();

    uint8_t req[RS485_FRAME_MAX], resp[MB_RESP_MAX];
    uint32_t last_board = 0, orange_until = 0;
    bool board_ok = true;

    for (;;) {
        size_t n = rs485_take_frame(req);
        uint32_t now = HAL_GetTick();
        if (n) {
            orange_until = now + 50u;
            size_t r = app_handle_frame(&app, req, n, resp, sizeof(resp));
            if (r) {
                rs485_send(resp, r);
                app_after_tx(&app);
            }
        }

        button_poll();
        sampler_poll();

        if (now - last_board >= 10000u || last_board == 0) {
            float t = NAN, h = NAN;
#if SIM_SENSOR
            /* SHT40이 붙어 있으면 실제 값, 없으면 가상 값 */
            board_ok = sht40_measure(&sht_io, &t, &h);
            if (!board_ok) {
                t = 30.0f;
                h = 45.0f;
                board_ok = true;
            }
#else
            board_ok = sht40_measure(&sht_io, &t, &h);
#endif
            app_on_board(&app, board_ok, t, h);
            last_board = now | 1u;
        }

        app_tick(&app);

        led(LED_GREEN, (now / 500u) & 1u);
        led(LED_ORANGE, (int32_t)(orange_until - now) > 0);
        led(LED_RED, adc_fault_now() || !board_ok);
        blue_led_update(now);

        HAL_IWDG_Refresh(&hiwdg);
    }
}
