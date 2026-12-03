/* global.h */
#ifndef GLOBAL_H
#define GLOBAL_H

#include <stdbool.h>
#include <stdint.h>
#include "traffic_light.h"  /* RoadId, ROAD_COUNT */

typedef enum {
    MODE_AUTO = 0,
    MODE_MANUAL,
    MODE_TUNING
} AppMode;

typedef enum {
    AUTO_RED1_GREEN2 = 0,
    AUTO_RED1_AMBER2,
    AUTO_GREEN1_RED2,
    AUTO_AMBER1_RED2,
    AUTO_ALL_RED          /* entry phase only when coming from TUNING */
} AutoPhase;

typedef enum {
    MAN_ALL_RED = 0,
    MAN_ROAD1_GREEN,
    MAN_ROAD1_AMBER,
    MAN_ROAD2_GREEN,
    MAN_ROAD2_AMBER
} ManualPhase;

typedef struct {
    uint16_t green_ticks;
    uint16_t amber_ticks;
    /* red_ticks KHÔNG lưu riêng trong thiết kế 4 pha: derived */
} RoadTiming;

typedef struct {
    RoadTiming roads[ROAD_COUNT];
} TrafficConfig;

typedef struct {
    AppMode mode;
    AutoPhase auto_phase;
    ManualPhase manual_phase;
    TrafficConfig active_config;
    bool initialized;
} AppContext;

typedef enum {
    CONFIG_OK = 0,
    CONFIG_ERR_NULL,
    CONFIG_ERR_RANGE,
    CONFIG_ERR_RELATION
} ConfigStatus;

void global_init(void);
AppMode global_get_mode(void);
void global_set_mode(AppMode mode);             /* chỉ mode_manager được gọi */
AutoPhase global_get_auto_phase(void);
void global_set_auto_phase(AutoPhase phase);    /* chỉ auto FSM được gọi */
ManualPhase global_get_manual_phase(void);
void global_set_manual_phase(ManualPhase phase);/* chỉ manual FSM được gọi */
void global_get_config(TrafficConfig *out);
ConfigStatus global_validate_config(const TrafficConfig *candidate);
ConfigStatus global_commit_config(const TrafficConfig *candidate);
uint32_t global_get_red_ticks(RoadId road, const TrafficConfig *config);
void global_get_snapshot(AppContext *out);

#endif
