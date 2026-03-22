# 保护板 BMS 裸机模板

## 说明

这是一个独立模板项目目录，目标是作为后续保护板项目的统一起点。

设计约束：

- MCU 基线：`STM32F0xx_StdPeriph_Driver`
- 调度模型：裸机协作式调度
- AFE 架构：可插拔适配层
- 协议约束：后续接入 `Sci_Upper` 时保留原地址空间不变

## 当前内容

- `docs/`：中文架构文档
- `src/core/`：通用数据模型、AFE 抽象、应用主控
- `src/storage/`：参数与估算值落盘抽象
- `src/policy/`：保护、均衡、SOC、SOH、低功耗策略层
- `src/port/`：`SH367305 / SH367309 / SH3673520 / bq76940` 统一 AFE 适配入口
- `tests/host/`：host 侧策略冒烟测试
- `external/`：外部依赖目录说明

当前完成度和剩余工作总览请看：

- [REMAINING_WORK_AND_CLOSEOUT.md](/Users/cs/Downloads/work/todo/030-309-template/bms-baremetal-template/docs/REMAINING_WORK_AND_CLOSEOUT.md)
- [STM32F0_STDPERIPH_BOARD_PORT.md](/Users/cs/Downloads/work/todo/030-309-template/bms-baremetal-template/docs/STM32F0_STDPERIPH_BOARD_PORT.md)
- [PARAMETER_PROFILE_MATRIX.md](/Users/cs/Downloads/work/todo/030-309-template/bms-baremetal-template/docs/PARAMETER_PROFILE_MATRIX.md)
- [STORAGE_AND_EVENT_STRATEGY.md](/Users/cs/Downloads/work/todo/030-309-template/bms-baremetal-template/docs/STORAGE_AND_EVENT_STRATEGY.md)
- [FAULT_GRADING_AND_RECOVERY.md](/Users/cs/Downloads/work/todo/030-309-template/bms-baremetal-template/docs/FAULT_GRADING_AND_RECOVERY.md)
- [FLASH_BACKEND_INTEGRATION.md](/Users/cs/Downloads/work/todo/030-309-template/bms-baremetal-template/docs/FLASH_BACKEND_INTEGRATION.md)
- [SOC_SOH_BALANCE_ADVANCED.md](/Users/cs/Downloads/work/todo/030-309-template/bms-baremetal-template/docs/SOC_SOH_BALANCE_ADVANCED.md)
- [SCI_UPPER_PHASE4.md](/Users/cs/Downloads/work/todo/030-309-template/bms-baremetal-template/docs/SCI_UPPER_PHASE4.md)
- [EVENT_LOG_PERSISTENCE.md](/Users/cs/Downloads/work/todo/030-309-template/bms-baremetal-template/docs/EVENT_LOG_PERSISTENCE.md)

## 外部依赖

本模板默认使用你提供的 `STM32F0xx_StdPeriph_Driver`，建议在落地项目时用以下两种方式之一接入：

1. 复制到 `external/STM32F0xx_StdPeriph_Driver/`
2. 在 IDE / build system 中直接引用你现有的标准库路径

## 建议迁移顺序

1. 先接入 `STM32F0xx_StdPeriph_Driver`
2. 再补 `bsp_mcu`、`uart/485`、`tick`、`watchdog`
3. 先用 `SH367309` 验证模板主链路
4. 再扩 `SH367305 / SH3673520 / bq76940`
5. 最后把现有 `Sci_Upper` 重构为模板的协议映射层
