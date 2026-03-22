# 低功耗上板联调清单

## 目标

这份清单用于把模板中的低功耗逻辑从 host 级验证推进到实板验证，重点覆盖：

- 功耗态切换是否符合策略
- `AFE` 与 `MCU` 是否按预期进入对应模式
- 唤醒路径是否可控
- 周期低功耗是否真正降低平均电流

## 1. 上板前静态确认

- 核对 [bms_board_stm32f0_stdperiph_project.c](/Users/cs/Downloads/work/todo/030-309-template/bms-baremetal-template/project_port/bms_board_stm32f0_stdperiph_project.c) 中这些宏是否与原理图一致：
  - `BMS_BOARD_RS485_*`
  - `BMS_BOARD_AFE_WAKE_*`
  - `BMS_BOARD_EXT_WAKE_*`
  - `BMS_BOARD_EXT_WAKE_DEBOUNCE_MS`
- 确认 `AFE_WAKE` 极性和板上实际一致
- 确认 `RS485 DE` 极性和收发器实际一致
- 确认 `EXTI` 唤醒脚是否带外部上拉/下拉，触发沿是否正确

## 2. 基础运行验证

- 上电后确认系统默认处于 `ACTIVE`
- 读取事件日志，确认存在 `BMS_EVENT_BOOT`
- 通过串口读 `0x2300 + SLEEP_RES1/SLEEP_RES2`
  - 确认 `sleep_poll_interval_ms`
  - 确认 `sleep_wake_window_ms`

## 3. IDLE 验证

条件：
- 无充电器
- 无负载
- 无通讯
- 无均衡
- 电流低于 `sleep_current_th_ma`

检查项：
- 达到 `idle_entry_delay_s` 后进入 `IDLE`
- `AFE` 进入 `Idle`
- `MCU` 执行 `Sleep(WFI)`
- 串口发一帧命令后能够立即响应

## 4. SLEEP 周期低功耗验证

条件：
- 满足 `IDLE` 条件并继续静置

检查项：
- 达到 `sleep_entry_delay_s` 后进入 `SLEEP`
- `AFE` 进入 `Sleep`
- `MCU` 执行 `Stop(WFI)`
- 平均电流相比 `ACTIVE/IDLE` 明显下降
- 系统不是每 `100ms` 反复全速运行，而是按 `sleep_poll_interval_ms` 周期唤醒

建议测量：
- 示波器看 `AFE_WAKE`
- 电流表记录 `ACTIVE / IDLE / SLEEP` 三档平均电流
- 串口抓包确认睡眠期无无意义高频响应

## 5. 通讯唤醒验证

检查项：
- 睡眠期发串口命令，系统被 `COMM` 唤醒
- 唤醒后在 `sleep_wake_window_ms` 内保持活跃
- 一帧命令处理完成前不会立刻回睡
- 日志里出现 `BMS_EVENT_WAKEUP`
  - `value = BMS_BOARD_WAKE_COMM`

## 6. EXTI 唤醒验证

检查项：
- 外部唤醒脚触发后系统从 `SLEEP` 醒来
- 日志里出现 `BMS_EVENT_WAKEUP`
  - `value = BMS_BOARD_WAKE_EXTI`
- 连续抖动不会造成多次误唤醒

建议方法：
- 函数发生器或按键短脉冲触发
- 测试 `BMS_BOARD_EXT_WAKE_DEBOUNCE_MS` 前后效果

## 7. SHIP 验证

检查项：
- 进入 `SHIP` 前先关闭 `USART`
- `RS485 DE` 回到安全态
- `AFE_WAKE` 拉低
- 日志里出现 `BMS_EVENT_SHIP_ENTER`
- 若启用 `BMS_BOARD_ENABLE_SHIP_STANDBY`
  - 确认系统确实进入 `Standby`
  - 确认只能由预期唤醒路径唤醒

## 8. 异常场景验证

- 有通讯活动时不应误进 `SLEEP`
- 有均衡时不应误进 `SLEEP`
- `PROTECT/LATCH/FATAL` 故障时不应进深睡
- `afe_comm_lost/sensor_fault` 时应保持 `ACTIVE`
- 非法低功耗参数写入应被拒绝

## 9. 建议记录资产

- 三档功耗实测表：`ACTIVE / IDLE / SLEEP`
- 唤醒路径表：`COMM / EXTI / PERIODIC`
- 参数矩阵：不同客户配置下的 `poll interval / wake window`
- 问题日志：误唤醒、串口丢帧、无法回睡、无法唤醒
