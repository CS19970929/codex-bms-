#ifndef BMS_BOARD_H
#define BMS_BOARD_H

#include <stdint.h>

void BmsBoard_InitMcu(void);
void BmsBoard_InitPeripherals(void);
uint32_t BmsBoard_GetMsTick(void);
void BmsBoard_FeedWatchdog(void);
void BmsComm_Poll(void);

#endif
