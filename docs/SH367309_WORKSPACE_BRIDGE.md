# SH367309 当前工作区桥接说明

## 1. 目的

该文件说明如何在不修改原始 `Code/Source` 目录的前提下，把模板仓库直接绑定到当前工作区已有的 `SH367309` 工程。

桥接实现文件：

- [bms_sh367309_bridge_workspace.c](/Users/cs/Downloads/work/todo/030-309-template/bms-baremetal-template/project_port/bms_sh367309_bridge_workspace.c)

## 2. 当前已绑定的原工程符号

- `InitAFE1()`
- `App_WakeUpAFE()`
- `UpdateVoltageFromBqMaximo()`
- `SH367309_DriverMos_Ctrl()`
- `AFE_IDLE()`
- `AFE_Sleep()`
- `AFE_SHIP()`
- `AFE_CheckStatus()`
- `MTPWrite()`
- `SH367309_Read_AFE1`
- `SH367309_Reg_Store`

## 3. 当前桥接行为

### 3.1 采样

- 单体电压来自 `SH367309_Read_AFE1.u16VCell[]`
- 温度来自 `SH367309_Read_AFE1.u16TempBat[]`
- 总压来自 `SH367309_Read_AFE1.u32VBat`
- 电流优先使用 `g_stCellInfoReport.u16Ichg / u16IDischg`

### 3.2 故障

故障位直接从：

- `REG_BSTATUS1`
- `REG_BSTATUS2`

映射到模板统一 fault bit。

### 3.3 执行器

- `CHG MOS` -> `SH367309_DriverMos_Ctrl(GPIO_CHG, ...)`
- `DSG MOS` -> `SH367309_DriverMos_Ctrl(GPIO_DSG, ...)`
- balance mask -> `MTPWrite(MTP_BALANCEH, ...)`

## 4. 风险与下一步

当前桥接已经足够作为模板与现工程之间的参考落点，但还不是完全板级验证版，主要差两项：

1. `charger_present / load_present` 仍基于现工程状态量推断
2. 温度通道数、电流缩放、balance bit 顺序还需要上板对照确认

建议下一步直接在真实 `STM32F0` 工程配置里，把该文件加入编译并跑一次静态检查。
