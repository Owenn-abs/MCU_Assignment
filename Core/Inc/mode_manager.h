/* mode_manager.h */
#ifndef MODE_MANAGER_H
#define MODE_MANAGER_H

#include <stdbool.h>
#include <stdint.h>
#include "global.h"

typedef struct {
    AppMode requested;
    bool transition_pending;
    uint32_t transition_count;
} ModeManager;

void mode_manager_init(void);
void mode_manager_run(void);              /* scheduled 10 ms */
bool mode_manager_request(AppMode target); /* yêu cầu, không đổi mode tức thì */

#endif
