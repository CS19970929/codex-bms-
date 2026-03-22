#include "bms_board_stm32f0_stdperiph.h"
#include "bms_board.h"

/*
 * This file intentionally stays template-level and project-agnostic.
 * It documents where the STM32F0xx_StdPeriph_Driver code should land.
 *
 * In a real project, add:
 * - stm32f0xx.h
 * - stm32f0xx_rcc.h
 * - stm32f0xx_gpio.h
 * - stm32f0xx_usart.h
 * - stm32f0xx_iwdg.h
 * - stm32f0xx_misc.h
 */

static volatile uint32_t g_bms_tick_ms;

void BmsBoard_StdPeriph_InitClock(void)
{
    /*
     * Typical work here:
     * 1. Select HSI/HSE/PLL.
     * 2. Configure AHB/APB clocks.
     * 3. Update SystemCoreClock.
     */
}

void BmsBoard_StdPeriph_InitTick(uint32_t sysclk_hz)
{
    (void)sysclk_hz;
    /*
     * Typical work here:
     * 1. Configure SysTick to 1ms.
     * 2. Increment g_bms_tick_ms in SysTick_Handler.
     */
}

void BmsBoard_StdPeriph_InitGpio(void)
{
    /*
     * Suggested GPIO groups:
     * - RS485 DE/RE
     * - AFE wake/sleep control
     * - charger/load detect
     * - debug LED
     * - key input
     */
}

void BmsBoard_StdPeriph_InitRs485Uart(void)
{
    /*
     * Suggested UART policy:
     * - interrupt driven RX
     * - half duplex direction control by GPIO
     * - protocol parsing stays outside BSP
     */
}

void BmsBoard_StdPeriph_InitWatchdog(void)
{
    /*
     * Configure IWDG here for the final project.
     */
}

uint32_t BmsBoard_StdPeriph_GetMsTick(void)
{
    return g_bms_tick_ms;
}

void BmsBoard_StdPeriph_FeedWatchdog(void)
{
}

void BmsBoard_StdPeriph_CommPoll(void)
{
}

/*
 * Weak bindings from the generic board interface to the STM32F0 StdPeriph port.
 * A project can keep these or override them in project_port/.
 */
#if defined(__GNUC__) || defined(__clang__)
#define BMS_WEAK __attribute__((weak))
#else
#define BMS_WEAK
#endif

BMS_WEAK void BmsBoard_InitMcu(void)
{
    BmsBoard_StdPeriph_InitClock();
    BmsBoard_StdPeriph_InitTick(8000000U);
}

BMS_WEAK void BmsBoard_InitPeripherals(void)
{
    BmsBoard_StdPeriph_InitGpio();
    BmsBoard_StdPeriph_InitRs485Uart();
    BmsBoard_StdPeriph_InitWatchdog();
}

BMS_WEAK uint32_t BmsBoard_GetMsTick(void)
{
    return BmsBoard_StdPeriph_GetMsTick();
}

BMS_WEAK void BmsBoard_FeedWatchdog(void)
{
    BmsBoard_StdPeriph_FeedWatchdog();
}

BMS_WEAK void BmsComm_Poll(void)
{
    BmsBoard_StdPeriph_CommPoll();
}
