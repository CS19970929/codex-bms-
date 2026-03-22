#ifndef BMS_BOARD_STM32F0_STDPERIPH_H
#define BMS_BOARD_STM32F0_STDPERIPH_H

#include <stdint.h>

/*
 * STM32F0xx_StdPeriph_Driver based board port skeleton.
 * Fill in the GPIO/USART/watchdog details in the project implementation stage.
 */

void BmsBoard_StdPeriph_InitClock(void);
void BmsBoard_StdPeriph_InitTick(uint32_t sysclk_hz);
void BmsBoard_StdPeriph_InitGpio(void);
void BmsBoard_StdPeriph_InitRs485Uart(void);
void BmsBoard_StdPeriph_InitWatchdog(void);
uint32_t BmsBoard_StdPeriph_GetMsTick(void);
void BmsBoard_StdPeriph_FeedWatchdog(void);
void BmsBoard_StdPeriph_CommPoll(void);

#endif
