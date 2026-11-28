/* hw_test.c - hardware bench tests (see hw_test.h). Hardware layer: may call
 * HAL. Every function is compiled only when its flag in app_config.h is 1. */
#include "hw_test.h"
#include "main.h"
#include "app_config.h"
#include "platform.h"
#include "scheduler.h"
#include "lcd.h"
#include "diagnostics.h"
#include <stdio.h>

extern TIM_HandleTypeDef htim2;

#if APP_LIGHT_SWEEP_TEST
/* Run the LCD without the application: lcd.c counts scheduler ticks, so TIM2
 * is started with an empty task list and lcd_task() is called once per tick. */
static uint32_t lcd_tick;

static void lcd_start(void)
{
    SCH_Init();
    (void)lcd_init(LCD_ADDRESS_7BIT, UI_PREVIEW_ROWS, UI_PREVIEW_COLS);
    lcd_tick = SCH_Get_Ticks();
    __HAL_TIM_CLEAR_FLAG(&htim2, TIM_FLAG_UPDATE);
    (void)HAL_TIM_Base_Start_IT(&htim2); /* on failure only the LCD stops */
}

static void lcd_poll(void)
{
    uint32_t tick = SCH_Get_Ticks();
    if (tick != lcd_tick) {
        lcd_tick = tick;
        lcd_task(); /* at most one I2C transaction per call */
    }
}

#define LIGHT_SWEEP_HOLD_MS 10000U /* each code is held 10 s */
#define LIGHT_SWEEP_LED_MS 500U    /* PA5 heartbeat while the test runs */

/* Current raw code 0..3 (= 00, 01, 10, 11); watch it in the debugger. */
volatile uint8_t light_sweep_code;

/* LCD rows "A1: x B1: x" / "A2: x B2: x": levels read back from the pins. */
static void light_sweep_show_pins(void)
{
    char row0[] = "A1: 0 B1: 0";
    char row1[] = "A2: 0 B2: 0";
    row0[4]  = HAL_GPIO_ReadPin(TL1_A_GPIO_Port, TL1_A_Pin) == GPIO_PIN_SET ? '1' : '0';
    row0[10] = HAL_GPIO_ReadPin(TL1_B_GPIO_Port, TL1_B_Pin) == GPIO_PIN_SET ? '1' : '0';
    row1[4]  = HAL_GPIO_ReadPin(TL2_A_GPIO_Port, TL2_A_Pin) == GPIO_PIN_SET ? '1' : '0';
    row1[10] = HAL_GPIO_ReadPin(TL2_B_GPIO_Port, TL2_B_Pin) == GPIO_PIN_SET ? '1' : '0';
    (void)lcd_write_at(0U, 0U, row0);
    (void)lcd_write_at(1U, 0U, row1);
}

/* Drive module 1 (D3-D4) and module 2 (D5-D6) through 00 -> 01 -> 10 -> 11
 * and repeat. Code = (A << 1) | B, as TRAFFIC_CODES_R1/R2:
 *   module 1: A = D4 (PB5),  B = D3 (PB3)
 *   module 2: A = D6 (PB10), B = D5 (PB4)
 * Timed by the 1 ms SysTick, so the lights keep sweeping even if TIM2 fails.
 * Both roads get the SAME code: code 10/01 may light GREEN on both roads,
 * bench use only. */
_Noreturn void hw_test_light_sweep(void)
{
    uint8_t code = 0U;
    uint32_t step_start = HAL_GetTick();
    uint32_t led_start = step_start;

    light_sweep_code = code;
    /* MX_GPIO_Init leaves PB3/PB4/PB5/PB10 as inputs: preload 00, then
       switch them to push-pull outputs with one BSRR write. */
    platform_traffic_enable(code, code);
    lcd_start();
    for (;;) {
        uint32_t now = HAL_GetTick();
        uint32_t tick = SCH_Get_Ticks();
        if (tick != lcd_tick) light_sweep_show_pins();
        lcd_poll();
        if (now - step_start >= LIGHT_SWEEP_HOLD_MS) {
            step_start += LIGHT_SWEEP_HOLD_MS;
            code = (uint8_t)((code + 1U) & 3U);
            light_sweep_code = code;
            platform_traffic_write(code, code);
        }
        if (now - led_start >= LIGHT_SWEEP_LED_MS) {
            led_start += LIGHT_SWEEP_LED_MS;
            platform_led_toggle(0U);
        }
    }
}
#endif

#if APP_LCD_PIN_DEBUG
/* "A1B1:ab A2B2:ab": the light pins read back (A1=D4, B1=D3, A2=D6, B2=D5). */
void hw_test_pin_row(char *text, size_t size)
{
    unsigned c1 = platform_traffic_read(0U), c2 = platform_traffic_read(1U);
    snprintf(text, size, "A1B1:%u%u A2B2:%u%u", (c1 >> 1) & 1U, c1 & 1U, (c2 >> 1) & 1U, c2 & 1U);
}
#endif

#if APP_RAW_LIGHT_TEST
/* Raw code on one road only (APP_RAW_LIGHT_TEST_ROAD), next code every 2 s.
 * traffic_init() keeps the application away from the lights in this mode. */
void hw_test_raw_light_step(void)
{
    uint8_t code = (uint8_t)((SCH_Get_Ticks() / 200U) % 4U);
    app_diagnostics.light_test_code = code;
    platform_light_test(APP_RAW_LIGHT_TEST_ROAD, code);
}
#endif
