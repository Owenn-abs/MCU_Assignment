#include "platform.h"
#include "main.h"
#include "app_config.h"
extern I2C_HandleTypeDef hi2c1;
#define TRAFFIC_MASK (TL1_A_Pin | TL1_B_Pin | TL2_A_Pin | TL2_B_Pin)
uint32_t platform_irq_save(void)
{
    uint32_t mask = __get_PRIMASK();
    __disable_irq();
    __DMB();
    return mask;
}
void platform_irq_restore(uint32_t mask) { __DMB(); __set_PRIMASK(mask); }
bool platform_button_raw(unsigned id)
{
    GPIO_TypeDef *const ports[] = {GPIOA, GPIOA, GPIOC, GPIOB, GPIOC};
    const uint16_t pins[] = {GPIO_PIN_8, GPIO_PIN_9, GPIO_PIN_7, GPIO_PIN_6, GPIO_PIN_13};
    return id < 5U && HAL_GPIO_ReadPin(ports[id], pins[id]) == GPIO_PIN_SET;
}
static uint32_t output_bits(uint8_t a, uint8_t b)
{
    return ((a & 2U) ? TL1_A_Pin : 0U) | ((a & 1U) ? TL1_B_Pin : 0U) |
           ((b & 2U) ? TL2_A_Pin : 0U) | ((b & 1U) ? TL2_B_Pin : 0U);
}
void platform_traffic_write(uint8_t a, uint8_t b)
{
    uint32_t set = output_bits(a, b);
    /* One BSRR transaction updates all four pins; no intermediate code. */
    GPIOB->BSRR = set | ((TRAFFIC_MASK & ~set) << 16U);
}
void platform_traffic_enable(uint8_t a, uint8_t b)
{
    platform_traffic_write(a, b); /* preload output latch before enabling */
    GPIO_InitTypeDef init = {0};
    init.Pin = TRAFFIC_MASK;
    init.Mode = GPIO_MODE_OUTPUT_PP;
    init.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOB, &init);
}
void platform_traffic_disable(void)
{
    GPIO_InitTypeDef init = {0};
    init.Pin = TRAFFIC_MASK;
    init.Mode = GPIO_MODE_INPUT;
    init.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOB, &init);
}
#if APP_LCD_PIN_DEBUG
/* Reads the input data register, i.e. the real pin level, not the latch. */
uint8_t platform_traffic_read(unsigned road)
{
    uint16_t pin_a = road == 0U ? TL1_A_Pin : TL2_A_Pin;
    uint16_t pin_b = road == 0U ? TL1_B_Pin : TL2_B_Pin;
    uint8_t a = HAL_GPIO_ReadPin(GPIOB, pin_a) == GPIO_PIN_SET ? 1U : 0U;
    uint8_t b = HAL_GPIO_ReadPin(GPIOB, pin_b) == GPIO_PIN_SET ? 1U : 0U;
    return (uint8_t)((a << 1) | b);
}
#endif
void platform_light_test(unsigned road, uint8_t code)
{
    if (road > 1U || code > 3U) return;
    uint32_t pins = road == 0U ? TL1_A_Pin | TL1_B_Pin : TL2_A_Pin | TL2_B_Pin;
    uint32_t set = road == 0U ? output_bits(code, 0U) : output_bits(0U, code);
    GPIOB->BSRR = set | ((pins & ~set) << 16U);
    GPIO_InitTypeDef init = {0};
    init.Pin = pins; init.Mode = GPIO_MODE_OUTPUT_PP; init.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOB, &init);
}
void platform_led_toggle(unsigned led)
{
    HAL_GPIO_TogglePin(led == 0U ? GPIOA : GPIOC, led == 0U ? GPIO_PIN_5 : GPIO_PIN_9);
}
void platform_led_write(unsigned led, bool on)
{
    HAL_GPIO_WritePin(led == 0U ? GPIOA : GPIOC, led == 0U ? GPIO_PIN_5 : GPIO_PIN_9, on ? GPIO_PIN_SET : GPIO_PIN_RESET);
}
static bool bus_available(uint8_t address)
{
    /* Sole-master bus, synchronous foreground calls. Reset a locally stuck
     * controller between transactions; no GPIO clock-pulsing recovery. */
    if (address == 0U || address >= 128U) return false;
    if (HAL_I2C_GetState(&hi2c1) != HAL_I2C_STATE_READY ||
        __HAL_I2C_GET_FLAG(&hi2c1, I2C_FLAG_BUSY) != RESET) {
        __HAL_RCC_I2C1_FORCE_RESET();
        __HAL_RCC_I2C1_RELEASE_RESET();
        hi2c1.State = HAL_I2C_STATE_RESET;
        (void)HAL_I2C_Init(&hi2c1);
        return false;
    }
    return true;
}
bool platform_i2c_tx(uint8_t address, const uint8_t *data, uint16_t length)
{
    return data && length && bus_available(address) &&
        HAL_I2C_Master_Transmit(&hi2c1, (uint16_t)(address << 1), (uint8_t *)data, length, I2C_TIMEOUT_MS) == HAL_OK;
}
bool platform_i2c_rx(uint8_t address, uint8_t *data, uint16_t length)
{
    return data && length && bus_available(address) &&
        HAL_I2C_Master_Receive(&hi2c1, (uint16_t)(address << 1), data, length, I2C_TIMEOUT_MS) == HAL_OK;
}
bool platform_i2c_probe(uint8_t address)
{
    return bus_available(address) && HAL_I2C_IsDeviceReady(&hi2c1, (uint16_t)(address << 1), 1U, I2C_TIMEOUT_MS) == HAL_OK;
}
