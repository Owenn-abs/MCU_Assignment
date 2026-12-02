#include "mode_manager.h"
#include "fsm_automatic.h"
#include "fsm_manual.h"
#include "fsm_tuning.h"
#include "button.h"
#include "software_timer.h"
#include "lcd_ui.h"
/* Mode key: hold BTN1 for BUTTON_LONG_PRESS_TICKS (1 s) -> next mode.
 * A short BTN1 press (CLICK, on release) stays GO1 / next light. */
#define KEY_MODE BUTTON_1
static ModeManager manager;
void mode_manager_init(void)
{
    manager = (ModeManager){0};
    global_set_mode(MODE_AUTO);
    traffic_fail_safe();
    fsm_automatic_enter(false); /* boot: lights already RED/RED from traffic_init */
    lcd_ui_set_page(LCD_PAGE_AUTO);
}
bool mode_manager_request(AppMode target)
{
    if ((unsigned)target > MODE_TUNING) return false;
    manager.requested = target;
    manager.transition_pending = target != global_get_mode();
    return true;
}
void mode_manager_run(void)
{
    if (button_take_event(KEY_MODE, BUTTON_EVENT_LONG_PRESS))
        mode_manager_request((AppMode)((global_get_mode() + 1U) % 3U));
    if (!manager.transition_pending) return;
    /* Every switch turns both roads RED at once (no amber). Only TUNING -> AUTO
     * also holds RED/RED for AUTO_CLEARANCE_TICKS, because AUTO turns a road
     * GREEN by itself while TUNING may have been blinking a light. */
    AppMode from = global_get_mode();
    switch (from) {
    case MODE_AUTO: fsm_automatic_exit(); break;
    case MODE_MANUAL: fsm_manual_exit(); break;
    case MODE_TUNING: fsm_tuning_exit(); break;
    }
    sw_timer_stop(SW_TIMER_TRAFFIC);
    sw_timer_stop(SW_TIMER_MANUAL_TRANSITION);
    for (unsigned i = 0; i < BUTTON_ID_COUNT; ++i) button_clear_events((ButtonId)i);
    traffic_fail_safe();
    global_set_mode(manager.requested);
    switch (manager.requested) {
    case MODE_AUTO: fsm_automatic_enter(from == MODE_TUNING); lcd_ui_set_page(LCD_PAGE_AUTO); break;
    case MODE_MANUAL: fsm_manual_enter(); lcd_ui_set_page(LCD_PAGE_MANUAL); break;
    case MODE_TUNING: fsm_tuning_enter(); lcd_ui_set_page(LCD_PAGE_TUNING); break;
    }
    manager.transition_pending = false;
    ++manager.transition_count;
}
