#include "button.h"
#include "app_config.h"
#include "platform.h"
#include <string.h>
static ButtonState buttons[BUTTON_ID_COUNT];
static bool suppressed[BUTTON_ID_COUNT];
static const uint8_t active[BUTTON_ID_COUNT] = BUTTON_ACTIVE_LEVELS;
static bool valid(ButtonId id) { return (unsigned)id < BUTTON_ID_COUNT; }
void button_init(void)
{
    memset(buttons, 0, sizeof buttons);
    memset(suppressed, 0, sizeof suppressed);
}
void button_scan(void)
{
    for (unsigned i = 0; i < BUTTON_ID_COUNT; ++i) {
        ButtonState *b = &buttons[i];
        bool pressed = platform_button_raw(i) == (active[i] != 0U);
        if (pressed != b->raw_pressed) {
            b->raw_pressed = pressed;
            b->stable_count = 1;
        } else if (b->stable_count < BUTTON_DEBOUNCE_TICKS) ++b->stable_count;
        if (b->stable_count >= BUTTON_DEBOUNCE_TICKS && pressed != b->stable_pressed) {
            bool was_long = b->long_sent; /* read before the reset below */
            b->stable_pressed = pressed;
            b->hold_ticks = 0;
            b->long_sent = false;
            b->repeat_wait = BUTTON_REPEAT_DELAY_TICKS;
            if (!suppressed[i]) {
                b->pending_events |= pressed ? BUTTON_EVENT_PRESSED : BUTTON_EVENT_RELEASED;
                /* Short press: released before LONG_PRESS, reported on release. */
                if (!pressed && !was_long) b->pending_events |= BUTTON_EVENT_CLICK;
            }
            if (!pressed) suppressed[i] = false;
        }
        if (b->stable_pressed && !suppressed[i]) {
            if (b->hold_ticks < UINT16_MAX) ++b->hold_ticks;
            if (b->hold_ticks >= BUTTON_LONG_PRESS_TICKS && !b->long_sent) {
                b->pending_events |= BUTTON_EVENT_LONG_PRESS;
                b->long_sent = true;
            }
            /* Auto-repeat while held: first after the delay, then periodic. */
            if (b->repeat_wait > 0U && --b->repeat_wait == 0U) {
                b->pending_events |= BUTTON_EVENT_REPEAT;
                b->repeat_wait = BUTTON_REPEAT_PERIOD_TICKS;
            }
        }
        if (!pressed && b->stable_count >= BUTTON_DEBOUNCE_TICKS) suppressed[i] = false;
    }
}
bool button_is_down(ButtonId id) { return valid(id) && buttons[id].stable_pressed; }
bool button_take_event(ButtonId id, ButtonEvent event)
{
    if (!valid(id)) return false;
    bool found = (buttons[id].pending_events & event) != 0U;
    buttons[id].pending_events &= (uint8_t)~event;
    return found;
}
void button_clear_events(ButtonId id)
{
    if (!valid(id)) return;
    buttons[id].pending_events = 0;
    /* Also suppress a partially debounced/held key until its release. */
    suppressed[id] = buttons[id].raw_pressed || buttons[id].stable_pressed;
}
