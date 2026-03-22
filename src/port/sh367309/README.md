# SH367309 适配说明

这个目录只负责 `SH367309` 的端口层接入，不放保护、均衡、SOC、SOH、低功耗策略。

当前模板采用“桥接层”方式接入真实项目：

- 模板核心只依赖 [bms_sh367309_bridge.h](/Users/cs/Downloads/work/todo/030-309-template/bms-baremetal-template/src/port/sh367309/bms_sh367309_bridge.h)
- 默认弱实现位于 `bms_sh367309_bridge_stub.c`
- 在真实项目中，只需要提供同名强实现即可覆盖默认桩函数

## 建议桥接到现有项目的接口

桥接源函数建议来自你现有项目中的：

- `InitAFE1()`
- `UpdateVoltageFromBqMaximo()`
- `AFE_IDLE()`
- `AFE_Sleep()`
- `AFE_SHIP()`
- `SH367309_DriverMos_Ctrl(GPIO_CHG / GPIO_DSG, ...)`
- `MTPWrite(MTP_BALANCEH, ...)`

## 建议接入内容

### 1. 采样桥接

将现有项目中的以下数据映射到 `BmsSampleData`：

- `u16VCell[]`
- `u16TempBat[]`
- `u32VBat`
- current
- charger/load detect

### 2. fault 桥接

将 AFE 硬件 fault 映射到 `BmsFaultBits`：

- `OV`
- `UV`
- `OCC`
- `OCD1/OCD2`
- `SC`
- `OTC/UTC`
- `OTD/UTD`

### 3. 控制桥接

将以下动作收敛到适配层：

- charge MOS enable/disable
- discharge MOS enable/disable
- balance mask write
- idle/sleep/ship mode

## 推荐做法

新增一个真实接入文件，例如：

- `project_port/bms_sh367309_bridge_project.c`

在该文件里把模板桥接接口转到你现有工程函数。这样模板目录可以长期保持稳定，不会和具体项目代码搅在一起。


## 约束

- 不要在该文件里加入协议解析
- 不要在该文件里加入 SOC / SOH / 均衡策略
- 不要在该文件里直接依赖 `Sci_Upper`
