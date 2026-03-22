#include "bms_board.h"

/*
 * Example project-side board file.
 * Replace with the real STM32F0xx_StdPeriph_Driver based implementation.
 */

void BmsBoard_InitMcu(void)
{
}

void BmsBoard_InitPeripherals(void)
{
}

uint32_t BmsBoard_GetMsTick(void)
{
    static uint32_t s_tick_ms;
    s_tick_ms += 1U;
    return s_tick_ms;
}

void BmsBoard_FeedWatchdog(void)
{
}

void BmsComm_Poll(void)
{
}
