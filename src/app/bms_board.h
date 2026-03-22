#ifndef BMS_BOARD_H
#define BMS_BOARD_H

#include <stdbool.h>
#include <stdint.h>

void BmsBoard_InitMcu(void);
void BmsBoard_InitPeripherals(void);
uint32_t BmsBoard_GetMsTick(void);
void BmsBoard_FeedWatchdog(void);
bool BmsBoard_CommReadByte(uint8_t *byte);
bool BmsBoard_CommWrite(const uint8_t *data, uint16_t length);

#endif
