#include "scheduler.h"
#include "app_config.h"
#include "platform.h"
#include <stddef.h>
#include <string.h>

static volatile sTask tasks[SCH_MAX_TASKS];
static volatile uint8_t count;
static volatile uint32_t ticks;
static uint32_t next_id;
static SchStats stats;
/* A periodic callback reserves its slot and ID while executing. */
static sTask running;
static bool dispatching, cancelled;

static bool id_in_use(uint32_t id)
{
    if (dispatching && running.TaskID == id) return true;
    for (unsigned i = 0; i < count; ++i)
        if (tasks[i].TaskID == id) return true;
    return false;
}

/* Caller holds interrupt mask. Equal deadlines retain insertion order. */
static void insert(sTask task)
{
    unsigned i = 0;
    while (i < count && task.Delay >= tasks[i].Delay) {
        task.Delay -= tasks[i].Delay;
        ++i;
    }
    for (unsigned j = count; j > i; --j) tasks[j] = tasks[j - 1U];
    if (i < count) tasks[i + 1U].Delay -= task.Delay;
    task.RunMe = (i == 0U && task.Delay == 0U);
    tasks[i] = task;
    ++count;
    if (count > stats.max_used) stats.max_used = count;
}

static void remove_at(unsigned i)
{
    /* All relative deadlines originate in one uint32_t delay horizon.
     * This sum cannot exceed the unchanged following absolute deadline. */
    if (i + 1U < count) tasks[i + 1U].Delay += tasks[i].Delay;
    for (unsigned j = i; j + 1U < count; ++j) tasks[j] = tasks[j + 1U];
    --count;
}

void SCH_Init(void)
{
    uint32_t key = platform_irq_save();
    count = 0;
    ticks = 0;
    next_id = 1;
    dispatching = cancelled = false;
    memset(&stats, 0, sizeof stats);
    memset(&running, 0, sizeof running);
    platform_irq_restore(key);
}

uint32_t SCH_Add_Task(SchTaskFn fn, uint32_t delay, uint32_t period)
{
    uint32_t key = platform_irq_save();
    if (fn == NULL) {
        ++stats.add_fail_invalid;
        platform_irq_restore(key);
        return SCH_INVALID_TASK_ID;
    }
    if (count + (dispatching && running.Period && !cancelled ? 1U : 0U) >= SCH_MAX_TASKS) {
        ++stats.add_fail_full;
        platform_irq_restore(key);
        return SCH_INVALID_TASK_ID;
    }
    while (next_id == 0U || id_in_use(next_id)) ++next_id;
    sTask task = {fn, delay, period, 0U, next_id++};
    insert(task);
    platform_irq_restore(key);
    return task.TaskID;
}

uint8_t SCH_Delete_Task(uint32_t id)
{
    uint32_t key = platform_irq_save();
    if (id != 0U && dispatching && running.TaskID == id && !cancelled) {
        cancelled = true;
        platform_irq_restore(key);
        return 1U;
    }
    for (unsigned i = 0; i < count; ++i) {
        if (tasks[i].TaskID == id) {
            remove_at(i);
            platform_irq_restore(key);
            return 1U;
        }
    }
    platform_irq_restore(key);
    return 0U;
}

void SCH_Update(void)
{
    ++ticks;
    if (count == 0U) return;
    if (tasks[0].Delay > 0U) --tasks[0].Delay;
    if (tasks[0].Delay == 0U) tasks[0].RunMe = 1U;
}

void SCH_Dispatch_Tasks(void)
{
    if (dispatching) return; /* No recursive dispatch from a callback. */
    for (unsigned budget = 0; budget < SCH_DISPATCH_BUDGET; ++budget) {
        uint32_t key = platform_irq_save();
        if (count == 0U || tasks[0].Delay != 0U) {
            platform_irq_restore(key);
            return;
        }
        running = tasks[0];
        remove_at(0);
        dispatching = true;
        cancelled = false;
        platform_irq_restore(key);
        running.pTask();
        key = platform_irq_save();
        ++stats.dispatched;
        if (running.Period != 0U && !cancelled) {
            running.Delay = running.Period;
            insert(running); /* Stable TaskID for periodic tasks. */
        }
        dispatching = false;
        platform_irq_restore(key);
    }
}

uint32_t SCH_Get_Ticks(void) { return ticks; }
void SCH_Get_Stats(SchStats *out)
{
    if (out == NULL) return;
    uint32_t key = platform_irq_save();
    *out = stats;
    out->ticks = ticks;
    platform_irq_restore(key);
}

#ifdef SCH_TESTING
/* Boundary injection for native tests, absent from production firmware. */
void SCH_Test_Seed(uint32_t tick, uint32_t id) { ticks = tick; next_id = id; }
#endif
