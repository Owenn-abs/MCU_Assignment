/* traffic_light.h */
#ifndef TRAFFIC_LIGHT_H
#define TRAFFIC_LIGHT_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    ROAD_1 = 0,
    ROAD_2 = 1,
    ROAD_COUNT = 2
} RoadId;

typedef enum {
    LIGHT_OFF = 0,
    LIGHT_RED,
    LIGHT_AMBER,
    LIGHT_GREEN
} LightColor;

typedef struct {
    LightColor road[ROAD_COUNT];
} TrafficPair;

typedef struct {
    uint8_t signal_a; /* 0 or 1 */
    uint8_t signal_b; /* 0 or 1 */
} TrafficSignalCode;

void traffic_init(void);
bool traffic_is_ready(void); /* false until both measured code tables are valid */
bool traffic_set_pair(LightColor road1, LightColor road2);
bool traffic_set(RoadId road, LightColor color);
TrafficPair traffic_get_pair(void);
bool traffic_is_pair_safe(TrafficPair candidate);
void traffic_fail_safe(void);

#endif
