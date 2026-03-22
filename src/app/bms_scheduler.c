#include "bms_scheduler.h"

void BmsScheduler_Init(void)
{
}

void BmsScheduler_Register(BmsSchedulerTask *task, BmsTaskHandler handler, uint32_t period_ms)
{
    if (task == 0)
    {
        return;
    }

    task->handler = handler;
    task->period_ms = period_ms;
    task->last_run_ms = 0U;
}

void BmsScheduler_RunDue(BmsSchedulerTask *tasks, uint32_t task_count, uint32_t now_ms)
{
    uint32_t i;

    for (i = 0U; i < task_count; ++i)
    {
        BmsSchedulerTask *task = &tasks[i];
        if ((task->handler != 0) && ((now_ms - task->last_run_ms) >= task->period_ms))
        {
            task->last_run_ms = now_ms;
            task->handler();
        }
    }
}
