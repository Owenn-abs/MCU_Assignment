#include "software_timer.h"
#include <string.h>
static SoftwareTimer timers[SW_TIMER_ID_COUNT];
static bool valid(SwTimerId id) { return (unsigned)id < SW_TIMER_ID_COUNT; }
void sw_timer_init(void) { memset(timers, 0, sizeof timers); }
bool sw_timer_start(SwTimerId id, uint32_t timeout)
{
    if (!valid(id) || timeout == 0U) return false;
    timers[id] = (SoftwareTimer){timeout, true, false};
    return true;
}
bool sw_timer_stop(SwTimerId id)
{
    if (!valid(id)) return false;
    timers[id] = (SoftwareTimer){0U, false, false};
    return true;
}
void sw_timer_update(void)
{
    for (unsigned i = 0; i < SW_TIMER_ID_COUNT; ++i) {
        if (timers[i].active && --timers[i].remaining_ticks == 0U) {
            timers[i].active = false;
            timers[i].expired = true;
        }
    }
}
bool sw_timer_is_expired(SwTimerId id) { return valid(id) && timers[id].expired; }
bool sw_timer_take_expired(SwTimerId id)
{
    bool expired = sw_timer_is_expired(id);
    if (valid(id)) timers[id].expired = false;
    return expired;
}
uint32_t sw_timer_remaining(SwTimerId id) { return valid(id) ? timers[id].remaining_ticks : 0U; }
