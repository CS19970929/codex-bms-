#ifndef BMS_BOARD_H
#define BMS_BOARD_H

#include "bms_types.h"

#include <stdbool.h>
#include <stdint.h>

typedef struct
{
    uint16_t rx_pending_bytes;
    uint16_t rx_overflow_count;
    bool tx_busy;
    bool wake_event;
} BmsBoardCommStatus;

typedef enum
{
    BMS_BOARD_WAKE_NONE = 0,
    BMS_BOARD_WAKE_PERIODIC,
    BMS_BOARD_WAKE_COMM,
    BMS_BOARD_WAKE_EXTI,
    BMS_BOARD_WAKE_RESET
} BmsBoardWakeSource;

void BmsBoard_InitMcu(void);
void BmsBoard_InitPeripherals(void);
uint32_t BmsBoard_GetMsTick(void);
void BmsBoard_FeedWatchdog(void);
void BmsBoard_PreparePowerState(BmsPowerState target_state);
void BmsBoard_EnterLowPower(BmsPowerState target_state);
void BmsBoard_EnterShipMode(void);
void BmsBoard_NotifyWakeup(BmsPowerState previous_state);
bool BmsBoard_CommReadByte(uint8_t *byte);
bool BmsBoard_CommWrite(const uint8_t *data, uint16_t length);
void BmsBoard_CommGetStatus(BmsBoardCommStatus *status);
BmsBoardWakeSource BmsBoard_GetAndClearWakeSource(void);

#endif
