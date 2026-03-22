#ifndef BMS_SCHEDULER_H
#define BMS_SCHEDULER_H

#include <stdint.h>

typedef void (*BmsTaskHandler)(void);

typedef struct
{
    BmsTaskHandler handler;
    uint32_t period_ms;
    uint32_t last_run_ms;
} BmsSchedulerTask;

void BmsScheduler_Init(void);
void BmsScheduler_Register(BmsSchedulerTask *task, BmsTaskHandler handler, uint32_t period_ms);
void BmsScheduler_RunDue(BmsSchedulerTask *tasks, uint32_t task_count, uint32_t now_ms);

#endif
