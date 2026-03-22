# SCI_Upper 参数页兼容矩阵

## 目标

本文件固定模板中 `0x2000 / 0x2100 / 0x2200 / 0x2300` 的页内顺序，作为后续继续向旧 `Sci_Upper` 完整兼容迁移的基线。

原则：
- 保持页锚点不变
- 先固定页内偏移语义
- 当前无法严格还原旧工程变量的项，先填模板稳定值

## `0x2000` 校准页

当前模板已显式命名的页内偏移：

- `0x2000 ~ 0x203F`
  - `VC1_K/B ... VC32_K/B`
- `0x2040 ~ 0x2045`
  - `AFE1_K/B`
  - `AFE2_K/B`
  - `VBUS_K/B`
- `0x2046 ~ 0x2049`
  - `ICHG_K/B`
  - `IDSG_K/B`
- `0x204A ~ 0x205D`
  - `TEMP1~TEMP6 K/B`
  - `TEMP_ENV1~TEMP_ENV3 K/B`
  - `TEMP_MOS K/B`

当前模板取值策略：
- 默认 `K = 1000`
- 默认 `B = 0`
- `IDSG_K` 暂用 `current_deadband_ma` 派生值占位

当前这 94 个校准槽位已经全部占住并显式命名，后续主要是替换真实数值来源。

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

当前模板按旧 `Sci_Upper.h` 的顺序固定了 56 个 word，覆盖：

- `0x2300 ~ 0x2307`
  - `balance`
- `0x2308 ~ 0x230F`
  - `current/cbc/cool head`
- `0x2310 ~ 0x2317`
  - `sleep`
- `0x2318 ~ 0x231B`
  - `soc`
- `0x231C ~ 0x231F`
  - `sys`
- `0x2320 ~ 0x232C`
  - `heat`
- `0x232D ~ 0x2337`
  - `cool`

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
- `SLEEP_RES1` -> `sleep_poll_interval_ms`
- `SLEEP_RES2` -> `sleep_wake_window_ms`
- `SOC_AH` -> `nominal_capacity_mah / 1000`
- `SOC_CYCLE_TIME` -> `design_capacity_mah / 1000`
- `HEAT_* / COOL_*` -> 温度阈值和延时的模板映射
- 其余保留槽位 -> `0`

说明：
- 这还不是旧工程的最终真实语义映射
- 但顺序已经固定下来，后续只需要替换数值来源，不需要再改页结构

## 下一步

优先级建议：

1. 形成“旧工程变量 -> 模板字段”的逐项对照表
2. 把 `0x2200` 页也像 `0x2300` 一样做偏移命名
3. 把参数区读写权限和量纲约束整理成单独矩阵
