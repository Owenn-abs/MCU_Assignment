/* software_timer.h */
#ifndef SOFTWARE_TIMER_H
#define SOFTWARE_TIMER_H

#include <stdint.h>
#include <stdbool.h>

typedef enum {
    SW_TIMER_TRAFFIC = 0,
    SW_TIMER_MANUAL_TRANSITION,
    SW_TIMER_TUNING_BLINK,      /* TUNING: nhấp nháy đèn đang chọn */
    SW_TIMER_TUNING_SAVED,      /* TUNING: 2 s nhấp nháy xanh sau khi Save */
    SW_TIMER_ID_COUNT
} SwTimerId;

typedef struct {
    uint32_t remaining_ticks;
    bool active;
    bool expired;
} SoftwareTimer;

void sw_timer_init(void);
bool sw_timer_start(SwTimerId id, uint32_t timeout_ticks);
bool sw_timer_stop(SwTimerId id);
void sw_timer_update(void);          /* scheduler gọi đúng 1 lần / tick */
bool sw_timer_is_expired(SwTimerId id);   /* chỉ quan sát */
bool sw_timer_take_expired(SwTimerId id); /* đọc & clear event */
uint32_t sw_timer_remaining(SwTimerId id);

#endif
