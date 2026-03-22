#include "bms_board_stm32f0_stdperiph.h"
#include "bms_board.h"

/*
 * Project-oriented STM32F0xx_StdPeriph_Driver board port.
 *
 * Default build stays host-friendly.
 * When integrating on the real target, enable BMS_USE_STM32F0_STDPERIPH in the
 * project build and adjust the pin/clock macros below to the real schematic.
 */

static volatile uint32_t g_project_tick_ms;
static uint32_t g_project_sysclk_hz = 8000000UL;

#if defined(BMS_USE_STM32F0_STDPERIPH)

#include "stm32f0xx.h"
#include "system_stm32f0xx.h"
#include "stm32f0xx_rcc.h"
#include "stm32f0xx_gpio.h"
#include "stm32f0xx_usart.h"
#include "stm32f0xx_iwdg.h"
#include "stm32f0xx_misc.h"
#include "stm32f0xx_pwr.h"
#include "stm32f0xx_exti.h"
#include "stm32f0xx_syscfg.h"

#ifndef BMS_BOARD_SYSCLK_HZ
#define BMS_BOARD_SYSCLK_HZ 8000000UL
#endif

#ifndef BMS_BOARD_RS485_BAUDRATE
#define BMS_BOARD_RS485_BAUDRATE 9600UL
#endif

#ifndef BMS_BOARD_RS485_USART
#define BMS_BOARD_RS485_USART USART1
#define BMS_BOARD_RS485_USART_IRQn USART1_IRQn
#define BMS_BOARD_RS485_USART_APB_CLOCK RCC_APB2Periph_USART1
#define BMS_BOARD_RS485_USART_APB_CLOCK_CMD RCC_APB2PeriphClockCmd
#endif

#ifndef BMS_BOARD_RS485_TX_PORT
#define BMS_BOARD_RS485_TX_PORT GPIOA
#define BMS_BOARD_RS485_TX_PIN GPIO_Pin_9
#define BMS_BOARD_RS485_TX_PIN_SOURCE GPIO_PinSource9
#define BMS_BOARD_RS485_TX_AF GPIO_AF_1
#endif

#ifndef BMS_BOARD_RS485_RX_PORT
#define BMS_BOARD_RS485_RX_PORT GPIOA
#define BMS_BOARD_RS485_RX_PIN GPIO_Pin_10
#define BMS_BOARD_RS485_RX_PIN_SOURCE GPIO_PinSource10
#define BMS_BOARD_RS485_RX_AF GPIO_AF_1
#endif

#ifndef BMS_BOARD_RS485_DE_PORT
#define BMS_BOARD_RS485_DE_PORT GPIOB
#define BMS_BOARD_RS485_DE_PIN GPIO_Pin_1
#endif

#ifndef BMS_BOARD_RS485_DE_ACTIVE_HIGH
#define BMS_BOARD_RS485_DE_ACTIVE_HIGH 1
#endif

#ifndef BMS_BOARD_AFE_WAKE_PORT
#define BMS_BOARD_AFE_WAKE_PORT GPIOB
#define BMS_BOARD_AFE_WAKE_PIN GPIO_Pin_0
#endif

#ifndef BMS_BOARD_IWDG_PRESCALER
#define BMS_BOARD_IWDG_PRESCALER IWDG_Prescaler_32
#endif

#ifndef BMS_BOARD_IWDG_RELOAD
#define BMS_BOARD_IWDG_RELOAD 1250U
#endif

#ifndef BMS_BOARD_EXT_WAKE_PORT
#define BMS_BOARD_EXT_WAKE_PORT GPIOA
#define BMS_BOARD_EXT_WAKE_PIN GPIO_Pin_0
#define BMS_BOARD_EXT_WAKE_PIN_SOURCE GPIO_PinSource0
#define BMS_BOARD_EXT_WAKE_PORT_SOURCE EXTI_PortSourceGPIOA
#define BMS_BOARD_EXT_WAKE_LINE EXTI_Line0
#define BMS_BOARD_EXT_WAKE_IRQn EXTI0_1_IRQn
#define BMS_BOARD_EXT_WAKE_TRIGGER EXTI_Trigger_Falling
#endif

#ifndef BMS_BOARD_EXT_WAKE_DEBOUNCE_MS
#define BMS_BOARD_EXT_WAKE_DEBOUNCE_MS 30U
#endif

#define BMS_BOARD_UART_RX_BUF_SIZE 128U

static volatile uint8_t g_uart_rx_buf[BMS_BOARD_UART_RX_BUF_SIZE];
static volatile uint16_t g_uart_rx_wr;
static volatile uint16_t g_uart_rx_rd;
static volatile uint16_t g_uart_rx_overflow;
static volatile bool g_uart_tx_busy;
static volatile bool g_uart_wake_event;
static volatile BmsBoardWakeSource g_board_wake_source = BMS_BOARD_WAKE_RESET;
static volatile uint32_t g_ext_wake_last_ms;

static const BmsBoardRs485UartConfig g_rs485_uart_cfg =
{
    BMS_BOARD_RS485_USART,
    BMS_BOARD_RS485_USART_IRQn,
    BMS_BOARD_RS485_BAUDRATE,
    BMS_BOARD_RS485_USART_APB_CLOCK,
    BMS_BOARD_RS485_USART_APB_CLOCK_CMD,
    {
        BMS_BOARD_RS485_TX_PORT,
        BMS_BOARD_RS485_TX_PIN,
        BMS_BOARD_RS485_TX_PIN_SOURCE,
        BMS_BOARD_RS485_TX_AF
    },
    {
        BMS_BOARD_RS485_RX_PORT,
        BMS_BOARD_RS485_RX_PIN,
        BMS_BOARD_RS485_RX_PIN_SOURCE,
        BMS_BOARD_RS485_RX_AF
    },
    BMS_BOARD_RS485_DE_PORT,
    BMS_BOARD_RS485_DE_PIN,
#if (BMS_BOARD_RS485_DE_ACTIVE_HIGH != 0)
    true
#else
    false
#endif
};

static const BmsBoardExtWakeConfig g_ext_wake_cfg =
{
    BMS_BOARD_EXT_WAKE_PORT,
    BMS_BOARD_EXT_WAKE_PIN,
    BMS_BOARD_EXT_WAKE_PIN_SOURCE,
    BMS_BOARD_EXT_WAKE_PORT_SOURCE,
    BMS_BOARD_EXT_WAKE_LINE,
    BMS_BOARD_EXT_WAKE_IRQn,
    BMS_BOARD_EXT_WAKE_TRIGGER
};

static void BmsBoard_EnableGpioClock(GPIO_TypeDef *port)
{
    if (port == GPIOA)
    {
        RCC_AHBPeriphClockCmd(RCC_AHBPeriph_GPIOA, ENABLE);
    }
    else if (port == GPIOB)
    {
        RCC_AHBPeriphClockCmd(RCC_AHBPeriph_GPIOB, ENABLE);
    }
    else if (port == GPIOC)
    {
        RCC_AHBPeriphClockCmd(RCC_AHBPeriph_GPIOC, ENABLE);
    }
    else if (port == GPIOD)
    {
        RCC_AHBPeriphClockCmd(RCC_AHBPeriph_GPIOD, ENABLE);
    }
    else if (port == GPIOF)
    {
        RCC_AHBPeriphClockCmd(RCC_AHBPeriph_GPIOF, ENABLE);
    }
}

static void BmsBoard_InitOutputPin(GPIO_TypeDef *port, uint16_t pin, BitAction default_level)
{
    GPIO_InitTypeDef gpio_init;

    BmsBoard_EnableGpioClock(port);
    GPIO_StructInit(&gpio_init);
    gpio_init.GPIO_Pin = pin;
    gpio_init.GPIO_Mode = GPIO_Mode_OUT;
    gpio_init.GPIO_OType = GPIO_OType_PP;
    gpio_init.GPIO_PuPd = GPIO_PuPd_NOPULL;
    gpio_init.GPIO_Speed = GPIO_Speed_Level_1;
    GPIO_Init(port, &gpio_init);
    GPIO_WriteBit(port, pin, default_level);
}

static void BmsBoard_UartPushRx(uint8_t byte)
{
    uint16_t next = (uint16_t)((g_uart_rx_wr + 1U) % BMS_BOARD_UART_RX_BUF_SIZE);

    g_uart_wake_event = true;
    g_board_wake_source = BMS_BOARD_WAKE_COMM;

    if (next != g_uart_rx_rd)
    {
        g_uart_rx_buf[g_uart_rx_wr] = byte;
        g_uart_rx_wr = next;
    }
    else
    {
        g_uart_rx_overflow++;
    }
}

static uint16_t BmsBoard_GetRxPendingBytes(void)
{
    if (g_uart_rx_wr >= g_uart_rx_rd)
    {
        return (uint16_t)(g_uart_rx_wr - g_uart_rx_rd);
    }

    return (uint16_t)(BMS_BOARD_UART_RX_BUF_SIZE - g_uart_rx_rd + g_uart_rx_wr);
}

static void BmsBoard_SetAfeWakePin(bool wake_active)
{
    if (wake_active)
    {
        GPIO_SetBits(BMS_BOARD_AFE_WAKE_PORT, BMS_BOARD_AFE_WAKE_PIN);
    }
    else
    {
        GPIO_ResetBits(BMS_BOARD_AFE_WAKE_PORT, BMS_BOARD_AFE_WAKE_PIN);
    }
}

const BmsBoardRs485UartConfig *BmsBoard_StdPeriph_GetRs485Config(void)
{
    return &g_rs485_uart_cfg;
}

const BmsBoardExtWakeConfig *BmsBoard_StdPeriph_GetExtWakeConfig(void)
{
    return &g_ext_wake_cfg;
}

void BmsBoard_StdPeriph_SetRs485Direction(bool tx_enable)
{
    if (g_rs485_uart_cfg.de_active_high == tx_enable)
    {
        GPIO_SetBits(g_rs485_uart_cfg.de_port, g_rs485_uart_cfg.de_pin);
    }
    else
    {
        GPIO_ResetBits(g_rs485_uart_cfg.de_port, g_rs485_uart_cfg.de_pin);
    }
}

bool BmsBoard_StdPeriph_UartWriteByte(uint8_t byte)
{
    while (USART_GetFlagStatus(g_rs485_uart_cfg.instance, USART_FLAG_TXE) == RESET)
    {
    }
    USART_SendData(g_rs485_uart_cfg.instance, byte);
    return true;
}

bool BmsBoard_StdPeriph_UartReadByte(uint8_t *byte)
{
    if ((byte == 0) || (g_uart_rx_rd == g_uart_rx_wr))
    {
        return false;
    }

    *byte = g_uart_rx_buf[g_uart_rx_rd];
    g_uart_rx_rd = (uint16_t)((g_uart_rx_rd + 1U) % BMS_BOARD_UART_RX_BUF_SIZE);
    return true;
}

void BmsBoard_StdPeriph_ClearRxBuffer(void)
{
    g_uart_rx_rd = 0U;
    g_uart_rx_wr = 0U;
    g_uart_rx_overflow = 0U;
    g_uart_wake_event = false;
}

static void BmsBoard_SetWakeSourceIfIdle(BmsBoardWakeSource source)
{
    if (g_board_wake_source == BMS_BOARD_WAKE_NONE)
    {
        g_board_wake_source = source;
    }
}

void BmsBoard_StdPeriph_GetCommStatus(BmsBoardCommStatus *status)
{
    if (status == 0)
    {
        return;
    }

    status->rx_pending_bytes = BmsBoard_GetRxPendingBytes();
    status->rx_overflow_count = g_uart_rx_overflow;
    status->tx_busy = g_uart_tx_busy;
    status->wake_event = g_uart_wake_event;
}

void BmsBoard_StdPeriph_InitTick(uint32_t sysclk_hz)
{
    g_project_sysclk_hz = (sysclk_hz != 0U) ? sysclk_hz : BMS_BOARD_SYSCLK_HZ;
    SysTick_Config(g_project_sysclk_hz / 1000U);
}

void BmsBoard_StdPeriph_InitGpio(void)
{
    GPIO_InitTypeDef gpio_init;

    BmsBoard_InitOutputPin(g_rs485_uart_cfg.de_port,
                           g_rs485_uart_cfg.de_pin,
                           g_rs485_uart_cfg.de_active_high ? Bit_RESET : Bit_SET);
    BmsBoard_InitOutputPin(BMS_BOARD_AFE_WAKE_PORT, BMS_BOARD_AFE_WAKE_PIN, Bit_SET);

    BmsBoard_EnableGpioClock(g_ext_wake_cfg.port);
    GPIO_StructInit(&gpio_init);
    gpio_init.GPIO_Pin = g_ext_wake_cfg.pin;
    gpio_init.GPIO_Mode = GPIO_Mode_IN;
    gpio_init.GPIO_PuPd = GPIO_PuPd_UP;
    gpio_init.GPIO_Speed = GPIO_Speed_Level_1;
    GPIO_Init(g_ext_wake_cfg.port, &gpio_init);
}

void BmsBoard_StdPeriph_InitRs485Uart(void)
{
    GPIO_InitTypeDef gpio_init;
    USART_InitTypeDef usart_init;
    NVIC_InitTypeDef nvic_init;

    BmsBoard_EnableGpioClock(g_rs485_uart_cfg.tx.port);
    BmsBoard_EnableGpioClock(g_rs485_uart_cfg.rx.port);
    g_rs485_uart_cfg.apb_clock_cmd(g_rs485_uart_cfg.apb_clock, ENABLE);

    GPIO_StructInit(&gpio_init);
    gpio_init.GPIO_Pin = g_rs485_uart_cfg.tx.pin;
    gpio_init.GPIO_Mode = GPIO_Mode_AF;
    gpio_init.GPIO_OType = GPIO_OType_PP;
    gpio_init.GPIO_PuPd = GPIO_PuPd_UP;
    gpio_init.GPIO_Speed = GPIO_Speed_Level_2;
    GPIO_Init(g_rs485_uart_cfg.tx.port, &gpio_init);

    gpio_init.GPIO_Pin = g_rs485_uart_cfg.rx.pin;
    GPIO_Init(g_rs485_uart_cfg.rx.port, &gpio_init);

    GPIO_PinAFConfig(g_rs485_uart_cfg.tx.port, g_rs485_uart_cfg.tx.pin_source, g_rs485_uart_cfg.tx.af);
    GPIO_PinAFConfig(g_rs485_uart_cfg.rx.port, g_rs485_uart_cfg.rx.pin_source, g_rs485_uart_cfg.rx.af);

    USART_StructInit(&usart_init);
    usart_init.USART_BaudRate = g_rs485_uart_cfg.baudrate;
    usart_init.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
    usart_init.USART_WordLength = USART_WordLength_8b;
    usart_init.USART_StopBits = USART_StopBits_1;
    usart_init.USART_Parity = USART_Parity_No;
    usart_init.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_Init(g_rs485_uart_cfg.instance, &usart_init);

    USART_ITConfig(g_rs485_uart_cfg.instance, USART_IT_RXNE, ENABLE);
    USART_Cmd(g_rs485_uart_cfg.instance, ENABLE);
    BmsBoard_StdPeriph_ClearRxBuffer();

    nvic_init.NVIC_IRQChannel = g_rs485_uart_cfg.irqn;
    nvic_init.NVIC_IRQChannelPriority = 1U;
    nvic_init.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&nvic_init);
}

void BmsBoard_StdPeriph_InitWatchdog(void)
{
    IWDG_WriteAccessCmd(IWDG_WriteAccess_Enable);
    IWDG_SetPrescaler(BMS_BOARD_IWDG_PRESCALER);
    IWDG_SetReload(BMS_BOARD_IWDG_RELOAD);
    IWDG_ReloadCounter();
    IWDG_Enable();
}

void BmsBoard_StdPeriph_InitExtWakeup(void)
{
    EXTI_InitTypeDef exti_init;
    NVIC_InitTypeDef nvic_init;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_SYSCFG, ENABLE);
    SYSCFG_EXTILineConfig(g_ext_wake_cfg.port_source, g_ext_wake_cfg.pin_source);

    EXTI_ClearITPendingBit(g_ext_wake_cfg.exti_line);
    EXTI_StructInit(&exti_init);
    exti_init.EXTI_Line = g_ext_wake_cfg.exti_line;
    exti_init.EXTI_Mode = EXTI_Mode_Interrupt;
    exti_init.EXTI_Trigger = g_ext_wake_cfg.trigger;
    exti_init.EXTI_LineCmd = ENABLE;
    EXTI_Init(&exti_init);

    nvic_init.NVIC_IRQChannel = g_ext_wake_cfg.irqn;
    nvic_init.NVIC_IRQChannelPriority = 0U;
    nvic_init.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&nvic_init);
}

uint32_t BmsBoard_StdPeriph_GetMsTick(void)
{
    return g_project_tick_ms;
}

void BmsBoard_StdPeriph_FeedWatchdog(void)
{
    IWDG_ReloadCounter();
}

void BmsBoard_StdPeriph_InitClock(void)
{
    SystemInit();
    SystemCoreClockUpdate();
    g_project_sysclk_hz = (SystemCoreClock != 0U) ? SystemCoreClock : BMS_BOARD_SYSCLK_HZ;
}

void BmsBoard_InitMcu(void)
{
    BmsBoard_StdPeriph_InitClock();
    BmsBoard_StdPeriph_InitTick(g_project_sysclk_hz);
}

void BmsBoard_InitPeripherals(void)
{
    BmsBoard_StdPeriph_InitGpio();
    BmsBoard_StdPeriph_InitExtWakeup();
    BmsBoard_StdPeriph_InitRs485Uart();
    BmsBoard_StdPeriph_InitWatchdog();
}

uint32_t BmsBoard_GetMsTick(void)
{
    return BmsBoard_StdPeriph_GetMsTick();
}

void BmsBoard_FeedWatchdog(void)
{
    BmsBoard_StdPeriph_FeedWatchdog();
}

void BmsBoard_PreparePowerState(BmsPowerState target_state)
{
    switch (target_state)
    {
    case BMS_POWER_ACTIVE:
        BmsBoard_SetAfeWakePin(true);
        break;

    case BMS_POWER_IDLE:
        BmsBoard_StdPeriph_SetRs485Direction(false);
        BmsBoard_SetAfeWakePin(true);
        break;

    case BMS_POWER_SLEEP:
    case BMS_POWER_SHIP:
        BmsBoard_StdPeriph_SetRs485Direction(false);
        BmsBoard_SetAfeWakePin(false);
        break;

    default:
        break;
    }
}

void BmsBoard_EnterLowPower(BmsPowerState target_state)
{
    BmsBoardCommStatus comm_status;

    if ((target_state != BMS_POWER_IDLE) && (target_state != BMS_POWER_SLEEP))
    {
        return;
    }

    BmsBoard_StdPeriph_GetCommStatus(&comm_status);
    if (comm_status.tx_busy || (comm_status.rx_pending_bytes != 0U))
    {
        return;
    }

    if (target_state == BMS_POWER_IDLE)
    {
        g_board_wake_source = BMS_BOARD_WAKE_NONE;
        PWR_EnterSleepMode(PWR_SLEEPEntry_WFI);
        BmsBoard_SetWakeSourceIfIdle(BMS_BOARD_WAKE_PERIODIC);
        return;
    }

    SysTick->CTRL &= ~SysTick_CTRL_TICKINT_Msk;
    g_board_wake_source = BMS_BOARD_WAKE_NONE;
    PWR_ClearFlag(PWR_FLAG_WU);
    PWR_EnterSTOPMode(PWR_Regulator_LowPower, PWR_STOPEntry_WFI);
    BmsBoard_SetWakeSourceIfIdle(BMS_BOARD_WAKE_PERIODIC);
    SystemCoreClockUpdate();
    g_project_sysclk_hz = (SystemCoreClock != 0U) ? SystemCoreClock : BMS_BOARD_SYSCLK_HZ;
    BmsBoard_StdPeriph_InitTick(g_project_sysclk_hz);
    BmsBoard_StdPeriph_InitRs485Uart();
    BmsBoard_StdPeriph_SetRs485Direction(false);
}

void BmsBoard_EnterShipMode(void)
{
#if defined(BMS_USE_STM32F0_STDPERIPH)
    g_board_wake_source = BMS_BOARD_WAKE_NONE;
    USART_Cmd(g_rs485_uart_cfg.instance, DISABLE);
    USART_ITConfig(g_rs485_uart_cfg.instance, USART_IT_RXNE, DISABLE);
    BmsBoard_StdPeriph_SetRs485Direction(false);
    BmsBoard_SetAfeWakePin(false);
    BmsBoard_StdPeriph_ClearRxBuffer();
    PWR_ClearFlag(PWR_FLAG_WU);
#if defined(BMS_BOARD_ENABLE_SHIP_STANDBY) && (BMS_BOARD_ENABLE_SHIP_STANDBY != 0)
    PWR_EnterSTANDBYMode();
#endif
#endif
}

void BmsBoard_NotifyWakeup(BmsPowerState previous_state)
{
    (void)previous_state;
    BmsBoard_SetAfeWakePin(true);
    BmsBoard_StdPeriph_SetRs485Direction(false);
    g_uart_wake_event = false;
}

bool BmsBoard_CommReadByte(uint8_t *byte)
{
    return BmsBoard_StdPeriph_UartReadByte(byte);
}

bool BmsBoard_CommWrite(const uint8_t *data, uint16_t length)
{
    uint16_t i;

    if ((data == 0) || (length == 0U))
    {
        return false;
    }

#if defined(BMS_USE_STM32F0_STDPERIPH)
    g_uart_tx_busy = true;
    BmsBoard_StdPeriph_SetRs485Direction(true);
    for (i = 0U; i < length; ++i)
    {
        (void)BmsBoard_StdPeriph_UartWriteByte(data[i]);
    }

    while (USART_GetFlagStatus(g_rs485_uart_cfg.instance, USART_FLAG_TC) == RESET)
    {
    }
    BmsBoard_StdPeriph_SetRs485Direction(false);
    g_uart_tx_busy = false;
#else
    (void)i;
#endif

    return true;
}

void BmsBoard_CommGetStatus(BmsBoardCommStatus *status)
{
    BmsBoard_StdPeriph_GetCommStatus(status);
}

BmsBoardWakeSource BmsBoard_GetAndClearWakeSource(void)
{
    const BmsBoardWakeSource source = g_board_wake_source;
    g_board_wake_source = BMS_BOARD_WAKE_NONE;
    return source;
}

void SysTick_Handler(void)
{
    g_project_tick_ms++;
}

void USART1_IRQHandler(void)
{
    if (USART_GetITStatus(g_rs485_uart_cfg.instance, USART_IT_RXNE) != RESET)
    {
        BmsBoard_UartPushRx((uint8_t)USART_ReceiveData(g_rs485_uart_cfg.instance));
        USART_ClearITPendingBit(g_rs485_uart_cfg.instance, USART_IT_RXNE);
    }
}

void EXTI0_1_IRQHandler(void)
{
    if (EXTI_GetITStatus(g_ext_wake_cfg.exti_line) != RESET)
    {
        const uint32_t now_ms = g_project_tick_ms;

        if ((uint32_t)(now_ms - g_ext_wake_last_ms) >= BMS_BOARD_EXT_WAKE_DEBOUNCE_MS)
        {
            g_ext_wake_last_ms = now_ms;
            g_board_wake_source = BMS_BOARD_WAKE_EXTI;
        }
        EXTI_ClearITPendingBit(g_ext_wake_cfg.exti_line);
    }
}

#else

void BmsBoard_StdPeriph_InitClock(void)
{
}

void BmsBoard_StdPeriph_InitTick(uint32_t sysclk_hz)
{
    g_project_sysclk_hz = sysclk_hz;
}

void BmsBoard_StdPeriph_InitGpio(void)
{
}

void BmsBoard_StdPeriph_InitRs485Uart(void)
{
}

void BmsBoard_StdPeriph_InitWatchdog(void)
{
}

void BmsBoard_StdPeriph_InitExtWakeup(void)
{
}

uint32_t BmsBoard_StdPeriph_GetMsTick(void)
{
    return g_project_tick_ms;
}

void BmsBoard_StdPeriph_FeedWatchdog(void)
{
}

void BmsBoard_PreparePowerState(BmsPowerState target_state)
{
    (void)target_state;
}

void BmsBoard_EnterLowPower(BmsPowerState target_state)
{
    (void)target_state;
}

void BmsBoard_EnterShipMode(void)
{
}

void BmsBoard_NotifyWakeup(BmsPowerState previous_state)
{
    (void)previous_state;
}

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

void BmsBoard_CommGetStatus(BmsBoardCommStatus *status)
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

BmsBoardWakeSource BmsBoard_GetAndClearWakeSource(void)
{
    return BMS_BOARD_WAKE_NONE;
}

void BmsComm_Poll(void)
{
}

#endif
