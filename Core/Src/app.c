#include "app.h"
#include "main.h"
#include "app_config.h"
#include "scheduler.h"
#include "software_timer.h"
#include "button.h"
#include "global.h"
#include "traffic_light.h"
#include "dht20.h"
#include "lcd_ui.h"
#include "lcd.h"
#include "fsm_automatic.h"
#include "fsm_manual.h"
#include "fsm_tuning.h"
#include "mode_manager.h"
#include "diagnostics.h"
static void add(SchTaskFn fn, uint32_t delay, uint32_t period)
{
    if (SCH_Add_Task(fn, delay, period) == SCH_INVALID_TASK_ID) {
        traffic_fail_safe();
        Error_Handler();
    }
}
void app_init(void)
{
    SCH_Init(); global_init(); sw_timer_init(); button_init(); traffic_init();
    lcd_ui_init(); dht20_init();
    fsm_automatic_init(); fsm_manual_init(); fsm_tuning_init(); mode_manager_init();
    /* Same-deadline stable order: inputs -> timers -> modes -> FSMs -> I/O.
     * Start at tick 1, so countdowns do not lose a tick at boot. */
    add(button_scan, 1U, 1U);
    add(sw_timer_update, 1U, 1U);
    add(mode_manager_run, 1U, 1U);
    add(fsm_automatic_run, 1U, 1U);
    add(fsm_manual_run, 1U, 1U);
    add(fsm_tuning_run, 1U, 1U);
    add(dht20_task, 1U, 1U);
    add(lcd_ui_task, 1U, LCD_UPDATE_TICKS);
    add(lcd_task, 1U, 1U);
    add(diagnostics_task, 10U, 10U);
    add(diagnostics_led1, 50U, 50U);
    add(diagnostics_led2, 100U, 100U);
    add(diagnostics_one_shot, 300U, 0U);
}
