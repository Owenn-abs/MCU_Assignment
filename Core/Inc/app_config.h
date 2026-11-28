#ifndef APP_CONFIG_H
#define APP_CONFIG_H
#include <stdint.h>

#define APP_TICK_MS 10U
#define SCH_MAX_TASKS 16U
#define SCH_DISPATCH_BUDGET 64U
#define BUTTON_DEBOUNCE_TICKS 3U
#define BUTTON_LONG_PRESS_TICKS 100U    /* hold BTN1 1 s = next mode */
#define BUTTON_REPEAT_DELAY_TICKS 50U   /* hold 0.5 s before auto-repeat starts */
#define BUTTON_REPEAT_PERIOD_TICKS 20U  /* then one REPEAT event every 0.2 s */
#define SENSOR_SAMPLE_TICKS 200U
#define SENSOR_STALE_TICKS 600U
#define LCD_UPDATE_TICKS 20U
#define TRAFFIC_GREEN_DEFAULT_TICKS 1000U
#define TRAFFIC_AMBER_DEFAULT_TICKS 300U
/* GREEN and AMBER: 1..99 s. TUNING wraps on this ring (99 + 1 -> 1, 1 - 1 -> 99). */
#define TRAFFIC_GREEN_MIN_TICKS 100U
#define TRAFFIC_GREEN_MAX_TICKS 9900U
#define TRAFFIC_AMBER_MIN_TICKS 100U
#define TRAFFIC_AMBER_MAX_TICKS 9900U
#define AUTO_CLEARANCE_TICKS 100U       /* TUNING -> AUTO: both RED 1 s before the first green */
#define TUNING_STEP_TICKS 100U
#define TUNING_BLINK_TICKS 50U          /* selected light toggles every 0.5 s */
#define TUNING_SAVED_TICKS 200U         /* after Save the roads take turns at GREEN: 2 s */

/* User-confirmed wiring 2026-11-26; codes changed by the user the same day
 * (was AMBER = 01, GREEN = 10): 00 OFF, 01 GREEN, 10 AMBER, 11 RED.
 * Code = (A << 1) | B. Road 1 A/B = D4/D3; road 2 A/B = D6/D5.
 * Array order: OFF, RED, AMBER, GREEN. Both modules use the same map.
 * Override VERIFIED=0 to exercise the uncalibrated-output guard. */
#ifndef TRAFFIC_CODES_VERIFIED
#define TRAFFIC_CODES_VERIFIED 1U
#endif
#define TRAFFIC_CODES_R1 {0U, 3U, 2U, 1U}
#define TRAFFIC_CODES_R2 {0U, 3U, 2U, 1U}

/* Module 1 buttons 1/2: BTN1 D7/PA8, BTN2 D8/PA9.
 * Module 2 buttons 1/2: BTN3 D9/PC7, BTN4 D10/PB6. USER: PC13 (read only,
 * no function: the mode key is BTN1 held for BUTTON_LONG_PRESS_TICKS).
 * Provisional active-low / pull-up. Verify using diagnostics.raw_buttons. */
#define BUTTON_ACTIVE_LEVELS {0U, 0U, 0U, 0U, 0U}
#define BUTTON_PULL_UP 1U
#define DHT20_ADDRESS_7BIT 0x38U
#define I2C_TIMEOUT_MS 2U

/* LCD1602, 3.3V, address supplied by user. Assumed PCF8574 wiring:
 * P0 RS, P1 RW, P2 E, P3 backlight (active high), P4..P7 D4..D7. */
#define LCD_ADDRESS_7BIT 0x21U
#define UI_PREVIEW_COLS 16U
#define UI_PREVIEW_ROWS 2U
#define LCD_RS_MASK 0x01U
#define LCD_ENABLE_MASK 0x04U
#define LCD_BACKLIGHT_MASK 0x08U
#define LCD_POWER_ON_TICKS 5U
#define LCD_RETRY_TICKS 100U
#define LCD_PROBE_TICKS 100U

/* Hardware bench tests, all implemented in Core/Src/hw_test.c (see hw_test.h).
 * 0 = off: the normal firmware contains none of this code. Enable at most one
 * (here, or with -D<FLAG>=1), rebuild and flash; set it back to 0 afterwards. */

/* Both light modules step 00 -> 01 -> 10 -> 11, 10 s per code; the LCD shows
 * the pin levels read back. Replaces the application. Bench use only: the same
 * code goes to both roads. */
#ifndef APP_LIGHT_SWEEP_TEST
#define APP_LIGHT_SWEEP_TEST 0U
#endif

/* Normal traffic control, but in AUTO/MANUAL the LCD bottom row shows the light
 * pins READ back, "A1B1:ab A2B2:ab" (A1=D4, B1=D3, A2=D6, B2=D5), instead of
 * temperature/humidity. TUNING keeps its own bottom row. */
#ifndef APP_LCD_PIN_DEBUG
#define APP_LCD_PIN_DEBUG 0U
#endif

/* Raw code on ONE road (APP_RAW_LIGHT_TEST_ROAD 0/1), next code every 2 s;
 * connect only that module. The application keeps away from the lights. */
#ifndef APP_RAW_LIGHT_TEST
#define APP_RAW_LIGHT_TEST 0U
#endif
#ifndef APP_RAW_LIGHT_TEST_ROAD
#define APP_RAW_LIGHT_TEST_ROAD 0U
#endif

static inline uint32_t app_ms_to_ticks_ceil(uint32_t ms)
{
    return ms / APP_TICK_MS + ((ms % APP_TICK_MS) != 0U);
}
#define APP_MS_TO_TICKS_CEIL(ms_) app_ms_to_ticks_ceil(ms_)
#endif
