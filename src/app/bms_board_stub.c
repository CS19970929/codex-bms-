#include "bms_board.h"

/*
 * Weak default hooks.
 * Replace these in the real project port layer.
 */
#if defined(__GNUC__) || defined(__clang__)
#define BMS_WEAK __attribute__((weak))
#else
#define BMS_WEAK
#endif

BMS_WEAK void BmsBoard_InitMcu(void)
{
}

BMS_WEAK void BmsBoard_InitPeripherals(void)
{
}

BMS_WEAK uint32_t BmsBoard_GetMsTick(void)
{
    static uint32_t s_fake_tick_ms;
    s_fake_tick_ms += 10U;
    return s_fake_tick_ms;
}

BMS_WEAK void BmsBoard_FeedWatchdog(void)
{
}

BMS_WEAK void BmsComm_Poll(void)
{
}
