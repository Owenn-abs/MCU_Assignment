#include "fsm_automatic.h"
#include "software_timer.h"
#include "app_config.h"
#include "lcd_ui.h"

static AutomaticFsm automatic;

/* Output of each state: lights of road 1 and road 2. */
static TrafficPair phase_lights(AutoPhase p)
{
    switch (p) {
    case AUTO_RED1_GREEN2: return (TrafficPair){{LIGHT_RED, LIGHT_GREEN}};
    case AUTO_RED1_AMBER2: return (TrafficPair){{LIGHT_RED, LIGHT_AMBER}};
    case AUTO_GREEN1_RED2: return (TrafficPair){{LIGHT_GREEN, LIGHT_RED}};
    case AUTO_AMBER1_RED2: return (TrafficPair){{LIGHT_AMBER, LIGHT_RED}};
    case AUTO_ALL_RED:
    default:               return (TrafficPair){{LIGHT_RED, LIGHT_RED}};
    }
}

/* How long each state lasts (ticks), from the active configuration. */
static uint32_t phase_ticks(AutoPhase p, const TrafficConfig *c)
{
    switch (p) {
    case AUTO_RED1_GREEN2: return c->roads[ROAD_2].green_ticks;
    case AUTO_RED1_AMBER2: return c->roads[ROAD_2].amber_ticks;
    case AUTO_GREEN1_RED2: return c->roads[ROAD_1].green_ticks;
    case AUTO_AMBER1_RED2: return c->roads[ROAD_1].amber_ticks;
    case AUTO_ALL_RED:
    default:               return AUTO_CLEARANCE_TICKS;
    }
}

/* Transition taken when the state's timer expires. */
static AutoPhase next_phase(AutoPhase p)
{
    switch (p) {
    case AUTO_RED1_GREEN2: return AUTO_RED1_AMBER2;
    case AUTO_RED1_AMBER2: return AUTO_GREEN1_RED2;
    case AUTO_GREEN1_RED2: return AUTO_AMBER1_RED2;
    case AUTO_AMBER1_RED2: return AUTO_RED1_GREEN2;
    case AUTO_ALL_RED:
    default:               return AUTO_RED1_GREEN2;
    }
}

/* Entry action, once per state: set the lights and start the state timer. */
static void enter_phase(AutoPhase p)
{
    TrafficConfig c;
    global_get_config(&c);
    automatic.phase = p;
    global_set_auto_phase(p);
    TrafficPair lights = phase_lights(p);
    if (global_validate_config(&c) != CONFIG_OK || !traffic_set_pair(lights.road[0], lights.road[1]) ||
        !sw_timer_start(SW_TIMER_TRAFFIC, phase_ticks(p, &c))) {
        traffic_fail_safe();
        sw_timer_stop(SW_TIMER_TRAFFIC);
    }
    automatic.entry_pending = false;
    lcd_ui_mark_dirty();
}

void fsm_automatic_init(void) { automatic = (AutomaticFsm){0}; }

void fsm_automatic_enter(bool clearance_first)
{
    sw_timer_stop(SW_TIMER_TRAFFIC);
    automatic.phase = clearance_first ? AUTO_ALL_RED : AUTO_RED1_GREEN2;
    automatic.entry_pending = true;
    global_set_auto_phase(automatic.phase);
}

void fsm_automatic_exit(void) { sw_timer_stop(SW_TIMER_TRAFFIC); automatic.entry_pending = false; }

void fsm_automatic_run(void)
{
    if (global_get_mode() != MODE_AUTO || !traffic_is_ready()) return;
    if (automatic.entry_pending) enter_phase(automatic.phase);
    else if (sw_timer_take_expired(SW_TIMER_TRAFFIC)) {
        ++automatic.transition_count;
        enter_phase(next_phase(automatic.phase));
    }
}
