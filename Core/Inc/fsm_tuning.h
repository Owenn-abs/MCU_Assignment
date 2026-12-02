/* fsm_tuning.h */
#ifndef FSM_TUNING_H
#define FSM_TUNING_H

#include <stdbool.h>
#include <stdint.h>
#include "global.h"

/* TUNE_EDIT : the selected light blinks; BTN1 next light, BTN2 save,
 *             BTN3 +1 s, BTN4 -1 s (holding BTN3/BTN4 repeats).
 * TUNE_SAVED: the roads take turns at GREEN for 2 s, keys are ignored,
 *             then back to TUNE_EDIT. */
typedef enum {
    TUNE_EDIT = 0,
    TUNE_SAVED
} TuningState;

/* BTN1 ring. RED is derived (R1 = G2 + A, R2 = G1 + A), so a RED field edits
 * the opposite GREEN. One AMBER value A is shared by both roads. */
typedef enum {
    TUNE_R1_GREEN = 0,
    TUNE_R1_RED,
    TUNE_R2_GREEN,
    TUNE_R2_RED,
    TUNE_AMBER,       /* both roads */
    TUNE_FIELD_COUNT
} TuningField;

typedef struct {
    TuningState state;
    TuningField selected;
    TrafficConfig draft;       /* chỉ lưu khi confirm */
    bool dirty;                /* draft khác cấu hình đang chạy */
    bool blink_on;             /* pha sáng/tắt của đèn đang nhấp nháy */
    ConfigStatus last_error;   /* != CONFIG_OK: lần chỉnh gần nhất bị từ chối */
} TuningFsm;

void fsm_tuning_init(void);
void fsm_tuning_enter(void);
void fsm_tuning_run(void);     /* scheduler task */
void fsm_tuning_exit(void);    /* discard draft nếu chưa Save */
bool fsm_tuning_get_draft(TrafficConfig *out, TuningField *field, TuningState *state);
ConfigStatus fsm_tuning_adjust(TuningField field, int32_t delta_ticks);
ConfigStatus fsm_tuning_last_error(void); /* LCD shows INVALID when != CONFIG_OK */

#endif
