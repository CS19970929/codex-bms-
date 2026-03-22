# SCI_Upper 参数页兼容矩阵

## 目标

本文件固定模板中 `0x2000 / 0x2100 / 0x2200 / 0x2300` 的页内顺序，作为后续继续向旧 `Sci_Upper` 完整兼容迁移的基线。

原则：
- 保持页锚点不变
- 先固定页内偏移语义
- 当前无法严格还原旧工程变量的项，先填模板稳定值

## `0x2000` 校准页

当前模板已显式命名的头部偏移：

- `0x2000` `VC1_K`
- `0x2001` `VC1_B`
- `0x2002` `VC2_K`
- `0x2003` `VC2_B`
- `0x2004` `VC3_K`
- `0x2005` `VC3_B`
- `0x2006` `VC4_K`
- `0x2007` `VC4_B`
- `0x2008` `AFE1_K`
- `0x2009` `AFE1_B`
- `0x200A` `VBUS_K`
- `0x200B` `VBUS_B`
- `0x200C` `ICHG_K`
- `0x200D` `ICHG_B`
- `0x200E` `IDSG_K`
- `0x200F` `IDSG_B`

当前模板取值策略：
- 默认 `K = 1000`
- 默认 `B = 0`
- `IDSG_K` 暂用 `current_deadband_ma` 派生值占位

后续应继续补：
- `VC5~VC32`
- `TEMP1~TEMPx`
- `ENV_TEMP`
- `MOS_TEMP`

## `0x2100` 保护参数页

当前模板已经通过 `bms_param_codec` 固定编码，主要承载：

- `cell OV/UV`
- `charge/discharge OT/UT`
- release threshold

这是当前最接近“可直接迁项目”的参数页。

## `0x2200` 其他参数页

当前模板已经通过 `bms_param_codec` 固定编码，主要承载：

- balance threshold
- sleep/idle delay
- nominal/design capacity
- SOH floor
- current deadband

## `0x2300` 通讯/系统页

当前模板按旧 `Sci_Upper.h` 的头部顺序固定了 16 个 word：

- `0x2300` `BALANCE_OV`
- `0x2301` `BALANCE_OW`
- `0x2302` `BALANCE_CW1`
- `0x2303` `BALANCE_CW2`
- `0x2304` `OPENTIME_ODD`
- `0x2305` `OPENTIME_EVEN`
- `0x2306` `OPENTIME_MOS`
- `0x2307` `OPENTIME_RES`
- `0x2308` `CS_CUR_CHGMAX`
- `0x2309` `CS_CUR_DSGMAX`
- `0x230A` `CBC_CUR_CHG`
- `0x230B` `CBC_CUR_DSG`
- `0x230C` `SLEEP_V_NORMAL`
- `0x230D` `SLEEP_TIME_NORMAL`
- `0x230E` `SOC_AH`
- `0x230F` `SOC_CYCLE_TIME`

当前模板映射关系：
- `BALANCE_OV` -> `balance_start_mv`
- `BALANCE_OW` -> `balance_delta_mv`
- `BALANCE_CW1` -> `balance_max_on_s`
- `BALANCE_CW2` -> `balance_min_off_s`
- `OPENTIME_ODD/EVEN` -> `balance_max_on_s / 2`
- `OPENTIME_MOS` -> `fault_trip_delay_ms`
- `OPENTIME_RES` -> `fault_release_delay_ms`
- `CS_CUR_CHGMAX` -> `current_deadband_ma / 10`
- `CS_CUR_DSGMAX` -> `sleep_current_th_ma / 10`
- `SLEEP_V_NORMAL` -> `sleep_entry_delay_s`
- `SLEEP_TIME_NORMAL` -> `idle_entry_delay_s`
- `SOC_AH` -> `nominal_capacity_mah / 1000`
- `SOC_CYCLE_TIME` -> `design_capacity_mah / 1000`

说明：
- 这还不是旧工程的最终真实语义映射
- 但顺序已经固定下来，后续只需要替换数值来源，不需要再改页结构

## 下一步

优先级建议：

1. 把 `0x2000` 校准页继续向 `VC5~VC32 / TEMPx` 扩展
2. 把 `0x2300` 后续 `sleep / soc / sys / heat / cool` 细分槽位继续补齐
3. 形成“旧工程变量 -> 模板字段”的逐项对照表
