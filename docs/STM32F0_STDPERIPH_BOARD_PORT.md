# `STM32F0xx_StdPeriph_Driver` 板级端口说明

## 1. 当前状态

[bms_board_stm32f0_stdperiph_project.c](/Users/cs/Downloads/work/todo/030-309-template/bms-baremetal-template/project_port/bms_board_stm32f0_stdperiph_project.c) 已经从注释骨架推进到“可直接落项目”的工程化骨架。

这版实现的特点是：

- host 构建默认仍可通过
- 真实目标工程中只要打开 `BMS_USE_STM32F0_STDPERIPH` 宏，就会编译进 `STM32F0xx_StdPeriph_Driver` 逻辑
- 板级差异点集中在少量宏定义，不需要重写整份 BSP

## 2. 已具备的板级能力

- `SystemInit + SystemCoreClockUpdate`
- `SysTick` 1ms 基准
- `GPIO` 输出口初始化
- `USART1 + RS485 DE` 基础初始化
- `USART RXNE` 中断入口
- `RX ring buffer + 驱动状态接口`
- `EXTI` 外部唤醒骨架
- `IWDG` 初始化与喂狗
- `BmsBoard_InitMcu / InitPeripherals / GetMsTick / FeedWatchdog` 通用入口
- `BmsBoard_PreparePowerState / EnterLowPower / NotifyWakeup` 低功耗板级钩子

## 3. 默认假设

当前文件里用了模板级默认假设，后续要按实际原理图替换：

- `USART1`
- `TX = PA9`
- `RX = PA10`
- `RS485_DE = PB1`
- `AFE_WAKE = PB0`
- `EXT_WAKE = PA0 / EXTI0`
- `baudrate = 9600`
- `sysclk = 8MHz`
- `ext wake debounce = 30ms`

这些默认值只是为了把结构固定下来，不代表你的最终硬件定义。

## 4. 项目落地时必须修改的宏

建议在工程编译选项或项目头文件里覆盖这些宏：

- `BMS_USE_STM32F0_STDPERIPH`
- `BMS_BOARD_SYSCLK_HZ`
- `BMS_BOARD_RS485_BAUDRATE`
- `BMS_BOARD_RS485_USART`
- `BMS_BOARD_RS485_USART_IRQn`
- `BMS_BOARD_RS485_USART_APB_CLOCK`
- `BMS_BOARD_RS485_USART_APB_CLOCK_CMD`
- `BMS_BOARD_RS485_TX_PORT`
- `BMS_BOARD_RS485_TX_PIN`
- `BMS_BOARD_RS485_TX_PIN_SOURCE`
- `BMS_BOARD_RS485_TX_AF`
- `BMS_BOARD_RS485_RX_PORT`
- `BMS_BOARD_RS485_RX_PIN`
- `BMS_BOARD_RS485_RX_PIN_SOURCE`
- `BMS_BOARD_RS485_RX_AF`
- `BMS_BOARD_RS485_DE_PORT`
- `BMS_BOARD_RS485_DE_PIN`
- `BMS_BOARD_AFE_WAKE_PORT`
- `BMS_BOARD_AFE_WAKE_PIN`
- `BMS_BOARD_EXT_WAKE_PORT`
- `BMS_BOARD_EXT_WAKE_PIN`
- `BMS_BOARD_EXT_WAKE_PIN_SOURCE`
- `BMS_BOARD_EXT_WAKE_PORT_SOURCE`
- `BMS_BOARD_EXT_WAKE_LINE`
- `BMS_BOARD_EXT_WAKE_IRQn`
- `BMS_BOARD_EXT_WAKE_TRIGGER`
- `BMS_BOARD_EXT_WAKE_DEBOUNCE_MS`
- `BMS_BOARD_IWDG_PRESCALER`
- `BMS_BOARD_IWDG_RELOAD`

## 5. 还没完成的板级工作

虽然这版已经不是空壳，但还没到最终量产 BSP：

- 时钟树还没有做成“多外部晶振/PLL 档位”切换
- `USART IRQ` 里已有接收缓存入口，协议收发已在上层 `comm/protocol` 处理
- `STOP` 唤醒源骨架已加，但还没按项目做成最终版 `EXTI/USART wakeup` 组合
- 没有 `DMA`
- 没有 `ADC / NTC / 继电器 / 充电器检测` 等板级采样链
- `HardFault/assert` 处理还没有落项目级异常策略
- 低功耗已经细分为 `IDLE -> Sleep(WFI)`、`SLEEP -> Stop(WFI)`，`SHIP` 已有板级入口但仍需项目级掉电策略

## 6. 建议下一步

1. 先按真实原理图替换上面的 GPIO/UART 宏
2. 再按硬件设计替换 `EXTI` 引脚、极性和中断组
3. 再把 `Sci_Upper` 收发缓冲接到 `USART IRQ + RS485 DE`
4. 再补 `Flash nvram / 事件记录 / fault log`
5. 最后做整机回放测试
