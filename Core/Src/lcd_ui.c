#include "lcd_ui.h"
#include "lcd.h"
#include "hw_test.h"
#include "global.h"
#include "fsm_tuning.h"
#include "dht20.h"
#include "software_timer.h"
#include "scheduler.h"
#include "app_config.h"
#include <stdio.h>
#include <string.h>
static LcdUiState ui;
static void line(unsigned row, const char *text)
{
    char padded[UI_PREVIEW_COLS + 1U];
    memset(padded, ' ', UI_PREVIEW_COLS);
    size_t n = strlen(text);
    if (n > UI_PREVIEW_COLS) n = UI_PREVIEW_COLS;
    memcpy(padded, text, n);
    padded[UI_PREVIEW_COLS] = '\0';
    if (strcmp(padded, lcd_preview_line(row))) lcd_write_at((uint8_t)row, 0U, padded);
}
void lcd_ui_init(void)
{
    ui = (LcdUiState){0};
    lcd_init(LCD_ADDRESS_7BIT, UI_PREVIEW_ROWS, UI_PREVIEW_COLS);
}
void lcd_ui_set_page(LcdPage page) { ui.page = page; ui.dirty = true; }
void lcd_ui_mark_dirty(void) { ui.dirty = true; }
void lcd_ui_set_selected_field(uint8_t field) { ui.selected_field = field; ui.dirty = true; }
void lcd_ui_task(void)
{
    char text[48];
    AppMode mode = global_get_mode();
    TrafficPair p = traffic_get_pair();
    const char colors[] = "ORYG";
    if (mode == MODE_TUNING) {
        TrafficConfig draft; TuningField field; TuningState state;
        fsm_tuning_get_draft(&draft, &field, &state);
        static const char *const names[TUNE_FIELD_COUNT] = {
            "G1 GREEN", "R1 RED", "G2 GREEN", "R2 RED", "AMBER 1+2"};
        uint32_t value;
        switch (field) {
        case TUNE_R1_GREEN: value = draft.roads[0].green_ticks; break;
        case TUNE_R1_RED:   value = global_get_red_ticks(ROAD_1, &draft); break;
        case TUNE_R2_GREEN: value = draft.roads[1].green_ticks; break;
        case TUNE_R2_RED:   value = global_get_red_ticks(ROAD_2, &draft); break;
        default:            value = draft.roads[0].amber_ticks; break; /* both roads */
        }
        snprintf(text, sizeof text, "TUNE %s", names[field]);
        line(0, text);
        snprintf(text, sizeof text, "%lu %s", (unsigned long)(value / 100U),
                 state == TUNE_SAVED ? "SAVED" : fsm_tuning_last_error() != CONFIG_OK ? "INVALID" : "DRAFT");
        line(1, text);
    } else if (mode == MODE_AUTO) {
        TrafficConfig config;
        global_get_config(&config);
        uint32_t remaining[2];
        uint32_t ticks = sw_timer_remaining(SW_TIMER_TRAFFIC);
        for (unsigned road = 0; road < ROAD_COUNT; ++road) {
            remaining[road] = ticks;
            if (p.road[road] == LIGHT_RED && p.road[1U - road] == LIGHT_GREEN)
                remaining[road] += config.roads[1U - road].amber_ticks;
            /* AUTO_ALL_RED is followed by RED1_GREEN2: road 1 also waits G2 + A2. */
            if (road == ROAD_1 && global_get_auto_phase() == AUTO_ALL_RED)
                remaining[road] += global_get_red_ticks(ROAD_1, &config);
            remaining[road] = (remaining[road] + 99U) / 100U;
        }
        snprintf(text, sizeof text, "A %c1:%lu %c2:%lu", colors[p.road[0]],
                 (unsigned long)remaining[0], colors[p.road[1]], (unsigned long)remaining[1]);
        line(0, text);
    } else {
        uint32_t ticks = sw_timer_remaining(SW_TIMER_MANUAL_TRANSITION);
        unsigned long seconds = (unsigned long)((ticks + 99U) / 100U);
        ManualPhase phase = global_get_manual_phase();
        if (phase == MAN_ROAD1_AMBER)
            snprintf(text, sizeof text, "MAN Y1:%lu R2", seconds);
        else if (phase == MAN_ROAD2_AMBER)
            snprintf(text, sizeof text, "MAN R1 Y2:%lu", seconds);
        else
            snprintf(text, sizeof text, "MAN %c1 %c2 HOLD", colors[p.road[0]], colors[p.road[1]]);
        line(0, text);
    }
    Dht20Sample sample;
    bool valid = dht20_get_latest(&sample);
    if (!valid || dht20_get_status() != DHT20_OK || (uint32_t)(SCH_Get_Ticks() - sample.sample_tick) > SENSOR_STALE_TICKS)
        snprintf(text, sizeof text, "%s", valid ? "ENV STALE/ERROR" : "ENV N/A");
    else {
        int32_t temp = sample.temperature_centi_c;
        uint32_t magnitude = (uint32_t)(temp < 0 ? -temp : temp);
        snprintf(text, sizeof text, "T:%s%lu.%luC H:%u.%u%%", temp < 0 ? "-" : "",
                 (unsigned long)(magnitude / 100U), (unsigned long)((magnitude / 10U) % 10U),
                 sample.humidity_centi_pct / 100U, (sample.humidity_centi_pct / 10U) % 10U);
        if (sample.humidity_centi_pct == 10000U)
            snprintf(text, sizeof text, "T:%s%lu.%luC H:100%%", temp < 0 ? "-" : "",
                     (unsigned long)(magnitude / 100U), (unsigned long)((magnitude / 10U) % 10U));
    }
#if APP_LCD_PIN_DEBUG
    hw_test_pin_row(text, sizeof text); /* bench test: pins read back, not the colour */
#endif
    if (mode != MODE_TUNING) line(1, text);
    if (!traffic_is_ready()) line(0, "CALIBRATE LIGHTS");
    ui.dirty = false;
    ui.last_refresh_tick = SCH_Get_Ticks();
}
