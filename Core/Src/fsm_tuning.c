#include "fsm_tuning.h"
#include "button.h"
#include "software_timer.h"
#include "app_config.h"
#include "lcd_ui.h"

/* TUNING keys: button module 1 (D7/D8) picks a light and saves,
 * button module 2 (D9/D10) changes its duration. Holding +/- repeats.
 * BTN1 acts on release (CLICK): holding it 1 s is the mode key. */
#define KEY_NEXT_LIGHT BUTTON_1
#define KEY_SAVE       BUTTON_2
#define KEY_INCREASE   BUTTON_3
#define KEY_DECREASE   BUTTON_4

static TuningFsm tuning;

/* Road shown for a field: road 2 for R2_GREEN / R2_RED, else road 1. */
static unsigned field_road(TuningField f)
{
    return (f == TUNE_R2_GREEN || f == TUNE_R2_RED) ? 1U : 0U;
}

/* TUNE_EDIT: a GREEN / RED field blinks on its own road, the other road RED;
 * the shared AMBER blinks on both roads together (AMBER, AMBER) <-> (OFF, OFF).
 * TUNE_SAVED: the two roads take turns at GREEN, the edited road first.
 * One road GREEN always means the other RED (the light driver rejects
 * anything else). Called only when the lamps change. */
static void show_lights(void)
{
    TuningField f = tuning.selected;
    unsigned road = field_road(f);
    TrafficPair pair = {{LIGHT_RED, LIGHT_RED}};
    if (tuning.state == TUNE_SAVED)
        pair.road[tuning.blink_on ? road : 1U - road] = LIGHT_GREEN;
    else if (f == TUNE_AMBER)
        pair.road[0] = pair.road[1] = tuning.blink_on ? LIGHT_AMBER : LIGHT_OFF;
    else
        pair.road[road] = !tuning.blink_on ? LIGHT_OFF :
                          (f == TUNE_R1_RED || f == TUNE_R2_RED) ? LIGHT_RED : LIGHT_GREEN;
    (void)traffic_set_pair(pair.road[0], pair.road[1]);
}

/* Start a new 0.5 s blink half-period in the given phase. */
static void restart_blink(bool on)
{
    tuning.blink_on = on;
    (void)sw_timer_start(SW_TIMER_TUNING_BLINK, TUNING_BLINK_TICKS);
    show_lights();
}

/* One step per press, plus one per auto-repeat while the key is held. */
static bool take_step(ButtonId key)
{
    bool pressed = button_take_event(key, BUTTON_EVENT_PRESSED);
    bool repeated = button_take_event(key, BUTTON_EVENT_REPEAT);
    return pressed || repeated;
}

void fsm_tuning_init(void) { tuning = (TuningFsm){0}; }

void fsm_tuning_enter(void)
{
    global_get_config(&tuning.draft);
    tuning.selected = TUNE_R1_GREEN;
    tuning.state = TUNE_EDIT;
    tuning.dirty = false;
    tuning.last_error = CONFIG_OK;
    (void)sw_timer_stop(SW_TIMER_TUNING_SAVED);
    restart_blink(false); /* begin dark: no lamp lights up in the switch tick */
}

void fsm_tuning_exit(void)
{
    (void)sw_timer_stop(SW_TIMER_TUNING_BLINK);
    (void)sw_timer_stop(SW_TIMER_TUNING_SAVED);
    global_get_config(&tuning.draft); /* discard unsaved edits */
    tuning.state = TUNE_EDIT;
    tuning.dirty = false;
}

bool fsm_tuning_get_draft(TrafficConfig *out, TuningField *field, TuningState *state)
{
    if (!out || !field || !state) return false;
    *out = tuning.draft; *field = tuning.selected; *state = tuning.state;
    return true;
}

ConfigStatus fsm_tuning_last_error(void) { return tuning.last_error; }

/* Every editable value lives on a ring of whole seconds MIN..MAX (1..99 s):
 * a step past MAX wraps to MIN, a step below MIN wraps to MAX. RED is derived
 * (R1 = G2 + A2), so a RED field moves the opposite GREEN on the GREEN ring;
 * the RED shown therefore wraps between A+1 and A+99. 64-bit arithmetic, so
 * any delta is safe. Public for unit testing/UI. */
ConfigStatus fsm_tuning_adjust(TuningField field, int32_t delta_ticks)
{
    if (global_get_mode() != MODE_TUNING || (unsigned)field >= TUNE_FIELD_COUNT) {
        tuning.last_error = CONFIG_ERR_RANGE;
        lcd_ui_mark_dirty();
        return CONFIG_ERR_RANGE;
    }
    TrafficConfig next = tuning.draft;
    bool amber = field == TUNE_AMBER;
    uint16_t *value;
    switch (field) {
    case TUNE_R1_GREEN: value = &next.roads[0].green_ticks; break;
    case TUNE_R1_RED:   value = &next.roads[1].green_ticks; break; /* R1 = G2 + A */
    case TUNE_R2_GREEN: value = &next.roads[1].green_ticks; break;
    case TUNE_R2_RED:   value = &next.roads[0].green_ticks; break; /* R2 = G1 + A */
    default:            value = &next.roads[0].amber_ticks; break; /* TUNE_AMBER */
    }
    int64_t min = amber ? TRAFFIC_AMBER_MIN_TICKS : TRAFFIC_GREEN_MIN_TICKS;
    int64_t max = amber ? TRAFFIC_AMBER_MAX_TICKS : TRAFFIC_GREEN_MAX_TICKS;
    int64_t span = max - min + TUNING_STEP_TICKS; /* number of values x step */
    int64_t offset = ((int64_t)*value - min + delta_ticks) % span;
    if (offset < 0) offset += span;
    *value = (uint16_t)(min + offset);
    if (amber) next.roads[1].amber_ticks = next.roads[0].amber_ticks; /* one amber */
    ConfigStatus status = global_validate_config(&next);
    if (status == CONFIG_OK) {
        tuning.draft = next;
        tuning.dirty = true;
    }
    tuning.last_error = status;
    lcd_ui_mark_dirty();
    return status;
}

void fsm_tuning_run(void)
{
    if (global_get_mode() != MODE_TUNING) return;
    /* Drain every key each tick, so nothing pressed during TUNE_SAVED is
     * replayed afterwards. Same-tick priority: next light > +/- > save. */
    bool next = button_take_event(KEY_NEXT_LIGHT, BUTTON_EVENT_CLICK);
    bool save = button_take_event(KEY_SAVE, BUTTON_EVENT_PRESSED);
    bool up = take_step(KEY_INCREASE);
    bool down = take_step(KEY_DECREASE);

    switch (tuning.state) {
    case TUNE_EDIT:
        if (next) {
            tuning.selected = (TuningField)((tuning.selected + 1U) % TUNE_FIELD_COUNT);
            tuning.last_error = CONFIG_OK;
            lcd_ui_set_selected_field((uint8_t)tuning.selected);
            restart_blink(true);
        } else if (up != down) { /* +/- together cancel out */
            (void)fsm_tuning_adjust(tuning.selected,
                                    up ? (int32_t)TUNING_STEP_TICKS : -(int32_t)TUNING_STEP_TICKS);
        } else if (save) {
            tuning.last_error = global_commit_config(&tuning.draft);
            if (tuning.last_error == CONFIG_OK) {
                tuning.dirty = false;
                tuning.state = TUNE_SAVED;
                (void)sw_timer_start(SW_TIMER_TUNING_SAVED, TUNING_SAVED_TICKS);
                restart_blink(true);
            }
            lcd_ui_mark_dirty();
        }
        break;
    case TUNE_SAVED: /* keys ignored; roads take turns at GREEN for 2 s */
        if (sw_timer_take_expired(SW_TIMER_TUNING_SAVED)) {
            tuning.state = TUNE_EDIT;
            restart_blink(true);
            lcd_ui_mark_dirty();
        }
        break;
    }
    if (sw_timer_take_expired(SW_TIMER_TUNING_BLINK)) restart_blink(!tuning.blink_on);
}
