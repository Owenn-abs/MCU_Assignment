/* fsm_automatic.h */
#ifndef FSM_AUTOMATIC_H
#define FSM_AUTOMATIC_H

#include <stdbool.h>
#include "global.h"

typedef struct {
    AutoPhase phase;
    bool entry_pending;         /* true -> chạy entry action một lần */
    uint32_t transition_count;  /* diagnostic */
} AutomaticFsm;

void fsm_automatic_init(void);
/* clearance_first: start in AUTO_ALL_RED (both RED, AUTO_CLEARANCE_TICKS)
 * before RED1_GREEN2. mode_manager passes true when coming from TUNING. */
void fsm_automatic_enter(bool clearance_first);
void fsm_automatic_run(void); /* scheduler task, 10 ms ví dụ */
void fsm_automatic_exit(void);

#endif
