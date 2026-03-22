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

BMS_WEAK void BmsBoard_PreparePowerState(BmsPowerState target_state)
{
    (void)target_state;
}

BMS_WEAK void BmsBoard_EnterLowPower(BmsPowerState target_state)
{
    (void)target_state;
}

BMS_WEAK void BmsBoard_EnterShipMode(void)
{
}

BMS_WEAK void BmsBoard_NotifyWakeup(BmsPowerState previous_state)
{
    (void)previous_state;
}

BMS_WEAK bool BmsBoard_CommReadByte(uint8_t *byte)
{
    (void)byte;
    return false;
}

BMS_WEAK bool BmsBoard_CommWrite(const uint8_t *data, uint16_t length)
{
    (void)data;
    (void)length;
    return true;
}

BMS_WEAK void BmsBoard_CommGetStatus(BmsBoardCommStatus *status)
{
    if (status == 0)
    {
        return;
    }

    status->rx_pending_bytes = 0U;
    status->rx_overflow_count = 0U;
    status->tx_busy = false;
    status->wake_event = false;
}

BMS_WEAK BmsBoardWakeSource BmsBoard_GetAndClearWakeSource(void)
{
    return BMS_BOARD_WAKE_NONE;
}
