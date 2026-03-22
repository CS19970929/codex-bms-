# 低功耗逻辑、策略、驱动说明

## 1. 设计目标

这份模板里的低功耗不是单纯“空闲就睡”，而是按保护板主流做法，拆成三层：

- 策略层：决定什么时候允许降功耗
- 执行层：决定 AFE 和 MOS 进入什么工作模式
- 板级驱动层：决定 MCU 进入 `Sleep/Stop` 哪一级，并负责唤醒恢复

核心原则：

- 安全优先：任何 `PROTECT/LATCH/FATAL` 级故障、采样无效、手动恢复场景都不允许深睡
- 客户体验优先：有通讯、有充电器、有负载、有均衡时不贸然进深睡
- AFE 与 MCU 解耦：AFE 的 `IDLE/SLEEP/SHIP` 和 MCU 的 `Sleep/Stop` 不是一回事，必须分层控制

## 2. 当前状态机

模板当前保留 4 个功耗态：

- `ACTIVE`
- `IDLE`
- `SLEEP`
- `SHIP`

对应关系如下：

- `ACTIVE`
  - AFE `Wake`
  - MCU 正常运行
- `IDLE`
  - AFE `Idle`
  - MCU `Sleep(WFI)`
  - 用于短时静置、快速唤醒
- `SLEEP`
  - AFE `Sleep`
  - MCU `Stop(WFI)`
  - 用于较长时间静置
  - 当前模板已带“周期轮询”机制，不会在睡眠期持续全速采样
- `SHIP`
  - AFE `Ship`
  - MCU 板级最深关断占位
  - 当前模板保留接口，不直接做固定实现

## 3. 策略层判定

当前 [bms_policy_power.c](/Users/cs/Downloads/work/todo/030-309-template/bms-baremetal-template/src/policy/bms_policy_power.c) 的主判定条件是：

- 电流必须小于 `sleep_current_th_ma`
- 不允许检测到 `charger_present/load_present`
- 不允许 `comm_active`
- 不允许均衡中
- `SLEEP` 额外要求运行态处于 `BOOT/STANDBY`
- 有 `afe_comm_lost/sensor_fault/manual_recovery_required/fault_level>=PROTECT` 时强制回 `ACTIVE`

延时策略：

- 满足静置条件先累计 `idle_seconds`
- 满足更严格静置条件再累计 `quiet_seconds`
- 先进入 `IDLE`
- 继续静置达到阈值后再进入 `SLEEP`

## 4. 驱动层实现

板级实现位于：

- [bms_board_stm32f0_stdperiph_project.c](/Users/cs/Downloads/work/todo/030-309-template/bms-baremetal-template/project_port/bms_board_stm32f0_stdperiph_project.c)

当前已实现：

- `BmsBoard_PreparePowerState()`
  - 调整 `RS485 DE`
  - 控制 `AFE_WAKE`
- `BmsBoard_EnterLowPower()`
  - `IDLE -> PWR_EnterSleepMode(WFI)`
  - `SLEEP -> PWR_EnterSTOPMode(LowPowerRegulator, WFI)`
  - `STOP` 唤醒后恢复 `SystemCoreClock/SysTick/UART`
- `BmsBoard_NotifyWakeup()`
  - 恢复 `AFE_WAKE`
  - 恢复 `RS485` 接收态
  - 清除串口唤醒标记
- `BmsBoard_EnterShipMode()`
  - 作为 `SHIP` 的板级落点
  - 当前模板默认只做安全占位
  - 若项目打开 `BMS_BOARD_ENABLE_SHIP_STANDBY`，可进入 `Standby`
- `BmsBoard_StdPeriph_InitExtWakeup()`
  - 已增加 `EXTI` 外部唤醒骨架
  - 默认使用模板级 `PA0 / EXTI0`
  - 后续只需按项目宏改成真实点火/按键/充电插入唤醒脚

## 5. 串口驱动与低功耗协同

当前串口驱动已经提供板级状态接口：

- `BmsBoard_CommGetStatus()`
- `BmsBoard_GetAndClearWakeSource()`

返回状态包括：

- `rx_pending_bytes`
- `rx_overflow_count`
- `tx_busy`
- `wake_event`

当前唤醒源抽象为：

- `BMS_BOARD_WAKE_NONE`
- `BMS_BOARD_WAKE_PERIODIC`
- `BMS_BOARD_WAKE_COMM`
- `BMS_BOARD_WAKE_EXTI`
- `BMS_BOARD_WAKE_RESET`

低功耗协同规则：

- 串口有待处理接收数据时，不进入 `Sleep/Stop`
- 串口发送中时，不进入 `Sleep/Stop`
- `RXNE` 中断到来时置位 `wake_event`
- `RXNE` 中断到来时，唤醒源记为 `COMM`
- `EXTI` 中断到来时，唤醒源记为 `EXTI`
- `EXTI` 当前已带项目级去抖骨架，默认 `30ms`
- 主控 `10ms` 任务读取串口状态，并将其并入 `comm_active`
- `Sleep/Stop` 返回后，如果没有其他显式唤醒源，则默认记为 `PERIODIC`

这意味着后续新增客户协议时，不需要单独改低功耗策略；只要协议共用这套串口驱动，低功耗链路天然兼容。

## 6. 周期低功耗

模板当前已经实现了 `SLEEP` 下的周期低功耗骨架，位置在：

- [bms_app.c](/Users/cs/Downloads/work/todo/030-309-template/bms-baremetal-template/src/core/bms_app.c)

当前行为：

- 一旦进入 `SLEEP`
  - 正常情况下不再每 `100ms` 跑完整 `AFE sample -> protection -> run_state`
  - 主控会直接回 `BmsBoard_EnterLowPower()`
- 只有两类场景会触发完整服务周期：
  - 通讯/串口唤醒事件
  - 周期轮询定时到期

当前模板默认参数是：

- `sleep poll interval = 5000ms`
- `wake service window = 1500ms`

含义：

- 每约 `5s` 做一次低频轮询采样
- 一旦被串口唤醒，保留约 `1.5s` 的活跃窗口，避免一帧命令还没处理完又马上回睡

这个实现更接近保护板常见思路：

- `ACTIVE/IDLE` 保响应
- `SLEEP` 保极低功耗
- 通过“周期检查 + 异步唤醒”兼顾风险检测和客户体验

这两个参数现在已经进入 `BmsConfig`：

- `sleep_poll_interval_ms`
- `sleep_wake_window_ms`

后续可以按项目、客户、AFE 特性直接调参数，不需要再改主控源码。

同时，`0x2300` 页当前已把这两个参数映射到：

- `SLEEP_RES1 -> sleep_poll_interval_ms`
- `SLEEP_RES2 -> sleep_wake_window_ms`

## 7. 低功耗事件留痕

当前事件日志已经增加：

- `BMS_EVENT_WAKEUP`
- `BMS_EVENT_SHIP_ENTER`

用途：

- 区分系统是被 `COMM` 还是 `PERIODIC` 拉醒
- 记录进入 `SHIP` 前的上一功耗态
- 为后续调试低功耗电流、假唤醒、通讯干扰提供基础证据

## 8. 当前边界

这版已经是工程化骨架，但还不是最终量产版本，主要还差：

- `EXTI/USART wake source` 的项目级精确引脚与触发极性配置
- `STOP` 后更完整的时钟树恢复
- `SHIP` 模式对应的板级掉电/锁存控制
- 通讯活跃度更细粒度统计，例如“最近一帧时间戳”
- 结合真实硬件验证 `AFE_WAKE` 极性和休眠电流
