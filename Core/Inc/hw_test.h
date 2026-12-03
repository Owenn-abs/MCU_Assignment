/* hw_test.h - hardware bench tests, all in Core/Src/hw_test.c.
 *
 * Each test is compiled only when its flag in app_config.h is 1. With every
 * flag at 0 (the normal firmware) none of this code is built.
 *
 *   APP_LIGHT_SWEEP_TEST  hw_test_light_sweep()     both modules 00->01->10->11,
 *                                                    10 s each; LCD shows pin bits
 *   APP_LCD_PIN_DEBUG     hw_test_pin_row()          normal run; LCD row 2 shows
 *                                                    the light pins read back
 *   APP_RAW_LIGHT_TEST    hw_test_raw_light_step()   one road, raw code every 2 s
 *
 * Kept free of HAL types: lcd_ui.c and diagnostics.c include it and are also
 * compiled by the host tests. Only hw_test.c touches the hardware. */
#ifndef HW_TEST_H
#define HW_TEST_H

#include <stddef.h>

_Noreturn void hw_test_light_sweep(void);    /* never returns */
void hw_test_pin_row(char *text, size_t size);
void hw_test_raw_light_step(void);        /* called from diagnostics_task */

#endif
