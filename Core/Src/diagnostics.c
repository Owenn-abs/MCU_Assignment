#include "diagnostics.h"
#include "platform.h"
#include "app_config.h"
#include "hw_test.h"
volatile AppDiagnostics app_diagnostics;
void diagnostics_led1(void) { platform_led_toggle(0U); }
void diagnostics_led2(void) { platform_led_toggle(1U); }
void diagnostics_one_shot(void) { ++app_diagnostics.one_shot_count; }
void diagnostics_task(void)
{
    static uint8_t address = 1U;
    for (unsigned i = 0; i < 5; ++i) app_diagnostics.raw_buttons[i] = platform_button_raw(i);
    if (address < 128U) {
        if (platform_i2c_probe(address) && app_diagnostics.i2c_count < 16U)
            app_diagnostics.i2c_found[app_diagnostics.i2c_count++] = address;
        ++address;
        app_diagnostics.i2c_scan_complete = address == 128U;
    }
    SchStats stats;
    SCH_Get_Stats(&stats);
    app_diagnostics.scheduler = stats;
#if APP_RAW_LIGHT_TEST
    hw_test_raw_light_step(); /* bench test, Core/Src/hw_test.c */
#endif
}
