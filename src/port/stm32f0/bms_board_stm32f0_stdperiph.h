#ifndef BMS_BOARD_STM32F0_STDPERIPH_H
#define BMS_BOARD_STM32F0_STDPERIPH_H

#include "bms_board.h"

#include <stdbool.h>
#include <stdint.h>

#if defined(BMS_USE_STM32F0_STDPERIPH)
#include "stm32f0xx.h"
#include "stm32f0xx_exti.h"
#include "stm32f0xx_gpio.h"
#include "stm32f0xx_rcc.h"
#include "stm32f0xx_usart.h"
#endif

/*
 * STM32F0xx_StdPeriph_Driver based board port skeleton.
 * Fill in the GPIO/USART/watchdog details in the project implementation stage.
 */

#if defined(BMS_USE_STM32F0_STDPERIPH)
typedef struct
{
    GPIO_TypeDef *port;
    uint16_t pin;
    uint8_t pin_source;
    uint8_t af;
} BmsBoardUartPinConfig;

typedef struct
{
    GPIO_TypeDef *port;
    uint16_t pin;
    uint8_t pin_source;
    uint8_t port_source;
    uint32_t exti_line;
    IRQn_Type irqn;
    EXTITrigger_TypeDef trigger;
} BmsBoardExtWakeConfig;

typedef struct
{
    USART_TypeDef *instance;
    IRQn_Type irqn;
    uint32_t baudrate;
    uint32_t apb_clock;
    void (*apb_clock_cmd)(uint32_t, FunctionalState);
    BmsBoardUartPinConfig tx;
    BmsBoardUartPinConfig rx;
    GPIO_TypeDef *de_port;
    uint16_t de_pin;
    bool de_active_high;
} BmsBoardRs485UartConfig;

const BmsBoardRs485UartConfig *BmsBoard_StdPeriph_GetRs485Config(void);
const BmsBoardExtWakeConfig *BmsBoard_StdPeriph_GetExtWakeConfig(void);
void BmsBoard_StdPeriph_SetRs485Direction(bool tx_enable);
bool BmsBoard_StdPeriph_UartWriteByte(uint8_t byte);
bool BmsBoard_StdPeriph_UartReadByte(uint8_t *byte);
void BmsBoard_StdPeriph_ClearRxBuffer(void);
void BmsBoard_StdPeriph_GetCommStatus(BmsBoardCommStatus *status);
void BmsBoard_StdPeriph_InitExtWakeup(void);
#endif

void BmsBoard_StdPeriph_InitClock(void);
void BmsBoard_StdPeriph_InitTick(uint32_t sysclk_hz);
void BmsBoard_StdPeriph_InitGpio(void);
void BmsBoard_StdPeriph_InitRs485Uart(void);
void BmsBoard_StdPeriph_InitWatchdog(void);
uint32_t BmsBoard_StdPeriph_GetMsTick(void);
void BmsBoard_StdPeriph_FeedWatchdog(void);

#endif
