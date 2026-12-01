#include "global.h"
#include "app_config.h"
#include <stddef.h>
#include <string.h>
static AppContext app;
void global_init(void)
{
    memset(&app, 0, sizeof app);
    for (unsigned r = 0; r < ROAD_COUNT; ++r)
        app.active_config.roads[r] = (RoadTiming){TRAFFIC_GREEN_DEFAULT_TICKS, TRAFFIC_AMBER_DEFAULT_TICKS};
    app.initialized = true;
}
AppMode global_get_mode(void) { return app.mode; }
void global_set_mode(AppMode m) { if ((unsigned)m <= MODE_TUNING) app.mode = m; }
AutoPhase global_get_auto_phase(void) { return app.auto_phase; }
void global_set_auto_phase(AutoPhase p) { if ((unsigned)p <= AUTO_ALL_RED) app.auto_phase = p; }
ManualPhase global_get_manual_phase(void) { return app.manual_phase; }
void global_set_manual_phase(ManualPhase p) { if ((unsigned)p <= MAN_ROAD2_AMBER) app.manual_phase = p; }
void global_get_config(TrafficConfig *out) { if (out) *out = app.active_config; }
void global_get_snapshot(AppContext *out) { if (out) *out = app; }
ConfigStatus global_validate_config(const TrafficConfig *c)
{
    if (!c) return CONFIG_ERR_NULL;
    for (unsigned r = 0; r < ROAD_COUNT; ++r) {
        if (c->roads[r].green_ticks < TRAFFIC_GREEN_MIN_TICKS || c->roads[r].green_ticks > TRAFFIC_GREEN_MAX_TICKS ||
            c->roads[r].amber_ticks < TRAFFIC_AMBER_MIN_TICKS || c->roads[r].amber_ticks > TRAFFIC_AMBER_MAX_TICKS)
            return CONFIG_ERR_RANGE;
    }
    /* One amber time for both roads. */
    if (c->roads[0].amber_ticks != c->roads[1].amber_ticks) return CONFIG_ERR_RELATION;
    return CONFIG_OK;
}
ConfigStatus global_commit_config(const TrafficConfig *c)
{
    ConfigStatus status = global_validate_config(c);
    if (status == CONFIG_OK) app.active_config = *c;
    return status;
}
uint32_t global_get_red_ticks(RoadId road, const TrafficConfig *c)
{
    if (!c || (unsigned)road >= ROAD_COUNT) return 0;
    unsigned other = 1U - (unsigned)road;
    return (uint32_t)c->roads[other].green_ticks + c->roads[other].amber_ticks;
}
