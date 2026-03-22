# 多 AFE 参考移植矩阵

## 1. 目的

这个矩阵不是再讲抽象架构，而是明确模板当前已经能从哪些参考工程里抓到真实桥接落点。

## 2. `SH367309`

模板参考文件：

- [bms_sh367309_bridge_workspace.c](/Users/cs/Downloads/work/todo/030-309-template/bms-baremetal-template/project_port/bms_sh367309_bridge_workspace.c)

当前映射状态：

- 已对上当前工作区现有工程真实符号
- 可以作为首个真实落地 AFE 参考桥接

## 3. `SH3673520`

模板参考文件：

- [bms_sh3673520_bridge_reference.c](/Users/cs/Downloads/work/todo/030-309-template/bms-baremetal-template/project_port/bms_sh3673520_bridge_reference.c)

参考工程来源：

- `SH3673520+STM32F072CBT6 DemoCode V1.2_20241227`

已固定的关键接口：

- `SH_AFE_RegisterInit`
- `SH_AFE_ReadRegister`
- `SH_AFE_GetBattInfo`
- `SH_AFE_SetChgMos`
- `SH_AFE_SetDsgMos`
- `SH_AFE_BalanceConfig`
- `SH_AFE_WorkModeConfig`
- `SH_AFE_ClearAllProtectFlag`
- 全局数据：
  - `Info`
  - `AFE`
  - `parameter`

当前结论：

- 已经足够作为模板桥接参考
- 还没有做真实编译验证，因为该官方工程仍是 `HAL` 风格、并且不在当前模板默认构建链里

## 4. `bq76940`

模板参考文件：

- [bms_bq76940_bridge_reference.c](/Users/cs/Downloads/work/todo/030-309-template/bms-baremetal-template/project_port/bms_bq76940_bridge_reference.c)

参考工程来源：

- `BMS_freertos版本`

已固定的关键接口：

- `BMS_SysInitialize`
- `BMS_HalCtrlWakeup`
- `BMS_HalCtrlSleep`
- `BMS_HalCtrlCharge`
- `BMS_HalCtrlDischarge`
- `BMS_HalCtrlCellsBalance`
- `Bms_HalMonitorCellVoltage`
- `Bms_HalMonitorBatteryVoltage`
- `Bms_HalMonitorBatteryCurrent`
- `Bms_HalMonitorCellTemperature`
- `Bms_HalMonitorLoadDetect`
- 全局数据：
  - `BMS_MonitorData`
  - `BMS_GlobalParam`
  - `BQ769X0_SampleData`
  - `Registers`

当前结论：

- 这份桥接更偏“参考工程对接模板”
- 由于原工程是 `HAL + RTOS`，不建议直接复用系统层，只建议复用 AFE/monitor/control 接口边界

## 5. `SH367305`

模板参考文件：

- [bms_sh367305_bridge_reference.c](/Users/cs/Downloads/work/todo/030-309-template/bms-baremetal-template/project_port/bms_sh367305_bridge_reference.c)

参考工程来源：

- `ch573-bms-master`

已固定的关键接口：

- `AFE_Init`
- `AFE_Process`
- `Sh_SetRunMode`
- `Sh_OpenChgMos`
- `Sh_ShutDChgMos`
- `Sh_OpenDsgMos`
- `Sh_ShutDDsgMos`
- `Sh_SetBalance`
- `Sh_DisableBalance`
- `Sh_ClrFlag`
- 全局数据：
  - `afeInfo`

当前结论：

- 已经足够作为 `SH367305` 模板桥接参考
- 这份桥接优先复用参考工程现有 `AFE_Process + afeInfo` 聚合链，而不是直接把寄存器级逻辑重新搬进模板

## 6. 当前模板的实际价值

到这一步，模板已经不是“支持多个 AFE 的抽象承诺”，而是：

- `SH367309` 有当前工作区真实桥接
- `SH3673520` 有官方例程参考桥接
- `bq76940` 有 `HAL/RTOS` 工程参考桥接
- `SH367305` 有 `ch573-bms-master` 参考桥接
