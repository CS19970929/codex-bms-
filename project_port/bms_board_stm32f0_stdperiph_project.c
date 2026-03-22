#include "bms_board_stm32f0_stdperiph.h"

/*
 * Project-oriented STM32F0xx_StdPeriph_Driver skeleton.
 * This file is still generic enough to stay in the template,
 * but structured close to a real project implementation.
 */

static volatile uint32_t g_project_tick_ms;

void BmsBoard_StdPeriph_InitClock(void)
{
    /*
     * Real project work:
     * - RCC_DeInit()
     * - enable HSI / HSE
     * - configure PLL
     * - switch SYSCLK
     * - update SystemCoreClock
     */
}

void BmsBoard_StdPeriph_InitTick(uint32_t sysclk_hz)
{
    (void)sysclk_hz;
    /*
     * Real project work:
     * - SysTick_Config(sysclk_hz / 1000U)
     */
}

void BmsBoard_StdPeriph_InitGpio(void)
{
    /*
     * Real project work:
     * - enable GPIOA/B/C/F clocks
     * - configure RS485 DE/RE
     * - configure AFE control pins
     * - configure detect pins
     */
}

void BmsBoard_StdPeriph_InitRs485Uart(void)
{
    /*
     * Real project work:
     * - enable USART clock
     * - AF pinmux
     * - baudrate / parity / stop bits
     * - RX IRQ
     */
}

void BmsBoard_StdPeriph_InitWatchdog(void)
{
    /*
     * Real project work:
     * - IWDG_WriteAccessCmd(...)
     * - IWDG_SetPrescaler(...)
     * - IWDG_SetReload(...)
     * - IWDG_Enable()
     */
}

uint32_t BmsBoard_StdPeriph_GetMsTick(void)
{
    return g_project_tick_ms;
}

void BmsBoard_StdPeriph_FeedWatchdog(void)
{
}

void BmsBoard_StdPeriph_CommPoll(void)
{
}

void SysTick_Handler(void)
{
    g_project_tick_ms++;
}
