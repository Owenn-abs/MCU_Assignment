#include "traffic_light.h"
#include "app_config.h"
#include "platform.h"
static const uint8_t codes[ROAD_COUNT][4] = {TRAFFIC_CODES_R1, TRAFFIC_CODES_R2};
static TrafficPair current;
static bool ready;
bool traffic_is_ready(void) { return ready; }
void traffic_init(void)
{
    ready = TRAFFIC_CODES_VERIFIED && !APP_RAW_LIGHT_TEST;
    for (unsigned r = 0; r < ROAD_COUNT; ++r) {
        unsigned seen = 0;
        for (unsigned c = 0; c < 4; ++c) {
            if (codes[r][c] > 3U) { ready = false; break; }
            seen |= 1U << codes[r][c];
        }
        if (seen != 15U) ready = false;
    }
    current = (TrafficPair){{LIGHT_OFF, LIGHT_OFF}};
    if (ready) {
        platform_traffic_enable(codes[0][LIGHT_RED], codes[1][LIGHT_RED]);
        current = (TrafficPair){{LIGHT_RED, LIGHT_RED}};
    } else platform_traffic_disable();
}
bool traffic_is_pair_safe(TrafficPair p)
{
    if ((unsigned)p.road[0] > LIGHT_GREEN || (unsigned)p.road[1] > LIGHT_GREEN) return false;
    /* GREEN needs the other road RED. AMBER needs the other road RED, or both
     * roads AMBER together (flashing amber; only TUNING shows it). */
    for (unsigned r = 0; r < ROAD_COUNT; ++r) {
        LightColor other = p.road[1U - r];
        if (p.road[r] == LIGHT_GREEN && other != LIGHT_RED) return false;
        if (p.road[r] == LIGHT_AMBER && other != LIGHT_RED && other != LIGHT_AMBER) return false;
    }
    return true;
}
bool traffic_set_pair(LightColor a, LightColor b)
{
    TrafficPair p = {{a, b}};
    if (!ready || !traffic_is_pair_safe(p)) return false;
    platform_traffic_write(codes[0][a], codes[1][b]);
    current = p;
    return true;
}
bool traffic_set(RoadId road, LightColor c)
{
    if ((unsigned)road >= ROAD_COUNT) return false;
    TrafficPair p = current;
    p.road[road] = c;
    return traffic_set_pair(p.road[0], p.road[1]);
}
TrafficPair traffic_get_pair(void) { return current; }
void traffic_fail_safe(void)
{
    if (ready) (void)traffic_set_pair(LIGHT_RED, LIGHT_RED);
    else platform_traffic_disable();
}
