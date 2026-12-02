/* button.h */
#ifndef BUTTON_H
#define BUTTON_H

#include <stdint.h>
#include <stdbool.h>

typedef enum {
    BUTTON_1 = 0,
    BUTTON_2,
    BUTTON_3,
    BUTTON_4,
    BUTTON_USER,     /* PC13: still scanned (raw_buttons), no function */
    BUTTON_ID_COUNT
} ButtonId;

typedef enum {
    BUTTON_EVENT_NONE         = 0U,
    BUTTON_EVENT_PRESSED      = (1U << 0),
    BUTTON_EVENT_RELEASED     = (1U << 1),
    BUTTON_EVENT_LONG_PRESS   = (1U << 2),
    BUTTON_EVENT_REPEAT       = (1U << 3), /* giữ nút: lặp sau DELAY, mỗi PERIOD */
    BUTTON_EVENT_CLICK        = (1U << 4)  /* nhấn ngắn: nhả ra trước khi đủ LONG_PRESS */
} ButtonEvent;

typedef struct {
    bool raw_pressed;             /* normalized logic; chưa debounce */
    bool stable_pressed;          /* sau debounce */
    uint16_t stable_count;        /* số mẫu raw liên tiếp phù hợp */
    uint16_t hold_ticks;          /* thời gian giữ liên tục */
    bool long_sent;               /* chỉ emit long press 1 lần */
    uint16_t repeat_wait;         /* số tick còn lại tới REPEAT kế tiếp */
    uint8_t pending_events;       /* bitmask ButtonEvent */
} ButtonState;

void button_init(void);
void button_scan(void);                       /* 10 ms foreground task */
bool button_is_down(ButtonId id);            /* stable_pressed */
bool button_take_event(ButtonId id, ButtonEvent event);
void button_clear_events(ButtonId id);      /* gọi lúc đổi mode nếu cần */

#endif
