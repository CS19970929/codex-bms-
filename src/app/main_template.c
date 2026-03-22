#include "bms_app.h"
#include "bms_board.h"
#include "bms_comm.h"
#include "bms_project_cfg.h"
#include "bms_scheduler.h"

int main(void)
{
    BmsSchedulerTask tasks[4];

    BmsBoard_InitMcu();
    BmsBoard_InitPeripherals();
    BmsScheduler_Init();

    BmsApp_Init(BMS_PROJECT_DEFAULT_AFE);
    BmsComm_Init(BmsApp_GetContextMutable(), BmsApp_GetConfigMutable());

    BmsScheduler_Register(&tasks[0], BmsApp_Task10ms, 10U);
    BmsScheduler_Register(&tasks[1], BmsApp_Task100ms, 100U);
    BmsScheduler_Register(&tasks[2], BmsApp_Task500ms, 500U);
    BmsScheduler_Register(&tasks[3], BmsApp_Task1s, 1000U);

    while (1)
    {
        const uint32_t now_ms = BmsBoard_GetMsTick();

        BmsComm_Poll();
        BmsScheduler_RunDue(tasks, 4U, now_ms);

        BmsBoard_FeedWatchdog();
    }
}
