#include "fsm_manual.h"
#include "button.h"
#include "software_timer.h"
#include "lcd_ui.h"
static ManualFsm manual;
static void enter_phase(ManualPhase phase)
{
    TrafficConfig c;
    TrafficPair p = {{LIGHT_RED, LIGHT_RED}};
    uint32_t duration = 0;
    global_get_config(&c);
    sw_timer_stop(SW_TIMER_MANUAL_TRANSITION);
    switch (phase) {
    case MAN_ROAD1_GREEN: p.road[0] = LIGHT_GREEN; break;
    case MAN_ROAD2_GREEN: p.road[1] = LIGHT_GREEN; break;
    case MAN_ROAD1_AMBER: p.road[0] = LIGHT_AMBER; duration = c.roads[0].amber_ticks; break;
    case MAN_ROAD2_AMBER: p.road[1] = LIGHT_AMBER; duration = c.roads[1].amber_ticks; break;
    default: break;
    }
    if (!traffic_set_pair(p.road[0], p.road[1]) || (duration && !sw_timer_start(SW_TIMER_MANUAL_TRANSITION, duration))) {
        traffic_fail_safe();
        sw_timer_stop(SW_TIMER_MANUAL_TRANSITION);
        phase = MAN_ALL_RED;
    }
    manual.phase = phase;
    global_set_manual_phase(phase);
    ++manual.transition_count;
    lcd_ui_mark_dirty();
}
/* The phase a request leads to; STOP (and none) means ALL_RED. */
static ManualPhase target_phase(ManualRequest req)
{
    return req == MAN_REQ_ROAD1_GO ? MAN_ROAD1_GREEN :
           req == MAN_REQ_ROAD2_GO ? MAN_ROAD2_GREEN : MAN_ALL_RED;
}
void fsm_manual_init(void) { manual = (ManualFsm){0}; }
void fsm_manual_enter(void)
{
    manual.pending_request = MAN_REQ_NONE;
    enter_phase(MAN_ALL_RED);
}
void fsm_manual_exit(void)
{
    sw_timer_stop(SW_TIMER_MANUAL_TRANSITION);
    manual.pending_request = MAN_REQ_NONE;
}
void fsm_manual_run(void)
{
    if (global_get_mode() != MODE_MANUAL || !traffic_is_ready()) return;
    /* BTN1 acts on release (CLICK): holding it 1 s is the mode key. */
    bool r1 = button_take_event(BUTTON_1, BUTTON_EVENT_CLICK);
    bool r2 = button_take_event(BUTTON_2, BUTTON_EVENT_PRESSED);
    bool stop = button_take_event(BUTTON_3, BUTTON_EVENT_PRESSED);
    (void)button_take_event(BUTTON_4, BUTTON_EVENT_PRESSED); /* reserved */
    /* Conflicting simultaneous GO requests resolve to all-red. */
    ManualRequest req = stop || (r1 && r2) ? MAN_REQ_ALL_RED :
                        r1 ? MAN_REQ_ROAD1_GO : r2 ? MAN_REQ_ROAD2_GO : MAN_REQ_NONE;
    bool amber = manual.phase == MAN_ROAD1_AMBER || manual.phase == MAN_ROAD2_AMBER;
    if (req != MAN_REQ_NONE) {
        /* During amber the latest request wins, but a STOP stays latched. */
        if (!amber || manual.pending_request != MAN_REQ_ALL_RED) manual.pending_request = req;
    }
    if (amber) {
        /* Amber ends straight in the requested phase, with no all-red gap:
         * one write turns (AMBER, RED) into (RED, GREEN). */
        if (sw_timer_take_expired(SW_TIMER_MANUAL_TRANSITION)) {
            enter_phase(target_phase(manual.pending_request));
            manual.pending_request = MAN_REQ_NONE;
        }
        return;
    }
    if (manual.pending_request == MAN_REQ_NONE) return;
    if (manual.phase == MAN_ALL_RED) {
        enter_phase(target_phase(manual.pending_request));
        manual.pending_request = MAN_REQ_NONE;
    } else if ((manual.phase == MAN_ROAD1_GREEN && manual.pending_request != MAN_REQ_ROAD1_GO) ||
               (manual.phase == MAN_ROAD2_GREEN && manual.pending_request != MAN_REQ_ROAD2_GO)) {
        enter_phase(manual.phase == MAN_ROAD1_GREEN ? MAN_ROAD1_AMBER : MAN_ROAD2_AMBER);
    } else manual.pending_request = MAN_REQ_NONE;
}
