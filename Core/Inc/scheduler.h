/* scheduler.h */
#ifndef SCHEDULER_H
#define SCHEDULER_H

#include <stdint.h>
#include <stdbool.h>

#define SCH_INVALID_TASK_ID (0U)

typedef void (*SchTaskFn)(void);

typedef struct {
    SchTaskFn pTask;
    uint32_t Delay;     /* delta ticks tới phần tử trước; head tính từ hiện tại */
    uint32_t Period;    /* ticks; 0 = one-shot */
    uint8_t RunMe;      /* đã đến hạn */
    uint32_t TaskID;   /* duy nhất khi task còn tồn tại */
} sTask;

typedef struct {
    uint32_t ticks;                /* số lần ISR tick */
    uint32_t dispatched;           /* task callback đã gọi */
    uint32_t add_fail_full;        /* mảng đầy */
    uint32_t add_fail_invalid;     /* pFunc NULL/invalid input */
    uint32_t max_used;             /* high-water mark */
} SchStats;

void SCH_Init(void);
uint32_t SCH_Add_Task(SchTaskFn pFunc, uint32_t DELAY, uint32_t PERIOD);
uint8_t SCH_Delete_Task(uint32_t taskID);       /* 1 = deleted, 0 = not found */
void SCH_Update(void);                         /* ISR only */
void SCH_Dispatch_Tasks(void);                 /* main only */
uint32_t SCH_Get_Ticks(void);                  /* [DESIGN] */
void SCH_Get_Stats(SchStats *out);             /* [DESIGN] */

#endif
