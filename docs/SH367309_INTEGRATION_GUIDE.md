# SH367309 模板接入指南

## 1. 目标

将当前模板目录中的 `SH367309` 适配层，与现有项目中已经验证过的：

- `InitAFE1`
- `UpdateVoltageFromBqMaximo`
- `SH367309_DriverMos_Ctrl`
- `AFE_IDLE / AFE_Sleep / AFE_SHIP`
- `MTPWrite`

进行桥接，而不修改模板核心层。

## 2. 模板对外要求

模板只要求你实现 [bms_sh367309_bridge.h](/Users/cs/Downloads/work/todo/030-309-template/bms-baremetal-template/src/port/sh367309/bms_sh367309_bridge.h) 中的函数。

也就是说，真实项目只需要额外新增一个桥接文件，不需要改：

- `src/core/bms_app.c`
- `src/core/bms_algo.c`
- `src/core/bms_afe.c`

## 3. 推荐桥接结构

建议新增一个项目侧文件：

- `project_port/bms_sh367309_bridge_project.c`

职责：

1. 调用现有 `InitAFE1()`
2. 调用现有 `UpdateVoltageFromBqMaximo()`
3. 将旧工程采样结构转成 `BmsSh367309BridgeSample`
4. 将旧工程 fault 位转成 `BmsSh367309BridgeFaults`
5. 将模板的 `enable/disable/balance/sleep` 调用转到旧工程符号

## 4. 关键映射建议

### 4.1 采样

- `cell_count`：映射 `SeriesNum`
- `cell_mv[i]`：映射 `SH367309_Read_AFE1.u16VCell[i]`
- `temp_dC[i]`：映射 `SH367309_Read_AFE1.u16TempBat[i]`
- `pack_mv`：映射 `SH367309_Read_AFE1.u32VBat`
- `current_ma`：映射旧工程电流值

说明：

如果旧工程当前电流单位、符号方向不统一，建议在桥接层统一，不要把这个问题带入模板核心。

### 4.2 fault

- `cell_ov`：映射 `REG_BSTATUS1.OV`
- `cell_uv`：映射 `REG_BSTATUS1.UV`
- `chg_oc`：映射 `REG_BSTATUS1.OCC`
- `dsg_oc`：映射 `REG_BSTATUS1.OCD1 | OCD2`
- `short_circuit`：映射 `REG_BSTATUS1.SC`
- `chg_ot / chg_ut`：映射 `REG_BSTATUS2.OTC / UTC`
- `dsg_ot / dsg_ut`：映射 `REG_BSTATUS2.OTD / UTD`

### 4.3 MOS 控制

建议直接桥接：

- `BmsSh367309Bridge_SetChargeEnable(true)` -> `SH367309_DriverMos_Ctrl(GPIO_CHG, 1)`
- `BmsSh367309Bridge_SetChargeEnable(false)` -> `SH367309_DriverMos_Ctrl(GPIO_CHG, 0)`
- `BmsSh367309Bridge_SetDischargeEnable(true)` -> `SH367309_DriverMos_Ctrl(GPIO_DSG, 1)`
- `BmsSh367309Bridge_SetDischargeEnable(false)` -> `SH367309_DriverMos_Ctrl(GPIO_DSG, 0)`

### 4.4 均衡

建议桥接到：

- `MTPWrite(MTP_BALANCEH, 2, ...)`

注意：

- 模板核心输出的是 `uint32_t balance_mask`
- 当前 `SH367309` 16 串场景只需要使用低 16 位
- 后续如果扩到更多串数，桥接层需要自行裁剪或分片

### 4.5 低功耗

建议桥接：

- `idle` -> `AFE_IDLE()`
- `sleep` -> `AFE_Sleep()`
- `ship` -> `AFE_SHIP()`

## 5. 接入原则

- 桥接层只做“旧工程数据/动作 <-> 模板接口”的翻译
- 不在桥接层里再写保护逻辑
- 不在桥接层里再写均衡策略
- 不在桥接层里接入 `Sci_Upper`

## 6. 后续建议

在 `SH367309` 桥接跑通后，再复制同样模式扩展：

- `SH367305`
- `SH3673520`
- `bq76940`

这样模板上层逻辑就能保持完全不变。

