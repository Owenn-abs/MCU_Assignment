/* fsm_manual.h */
#ifndef FSM_MANUAL_H
#define FSM_MANUAL_H

#include <stdbool.h>
#include <stdint.h>
#include "global.h"

typedef enum {
    MAN_REQ_NONE = 0,
    MAN_REQ_ROAD1_GO,
    MAN_REQ_ROAD2_GO,
    MAN_REQ_ALL_RED
} ManualRequest;

typedef struct {
    ManualPhase phase;
    ManualRequest pending_request;
    bool entry_pending;
    uint32_t transition_count;
} ManualFsm;

void fsm_manual_init(void);
void fsm_manual_enter(void);
void fsm_manual_run(void);    /* scheduler task */
void fsm_manual_exit(void);

#endif
