#ifndef DIAGNOSTICS_H
#define DIAGNOSTICS_H
#include <stdint.h>
#include "scheduler.h"
typedef struct {
    uint8_t raw_buttons[5];
    uint8_t i2c_found[16];
    uint8_t i2c_count;
    uint8_t i2c_scan_complete;
    uint8_t light_test_code;
    uint32_t one_shot_count;
    SchStats scheduler;
} AppDiagnostics;
/* Foreground-owned, read-only to application; visible to debugger. */
extern volatile AppDiagnostics app_diagnostics;
void diagnostics_task(void);
void diagnostics_led1(void);
void diagnostics_led2(void);
void diagnostics_one_shot(void);
#endif
