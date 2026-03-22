# 故障分级与恢复策略

## 1. 当前实现

模板已经从“只有 fault bit”推进到“故障分级”：

- [bms_policy_protection.h](/Users/cs/Downloads/work/todo/030-309-template/bms-baremetal-template/src/policy/bms_policy_protection.h)
- [bms_policy_protection.c](/Users/cs/Downloads/work/todo/030-309-template/bms-baremetal-template/src/policy/bms_policy_protection.c)
- [bms_types.h](/Users/cs/Downloads/work/todo/030-309-template/bms-baremetal-template/src/core/bms_types.h)

新增运行时字段：

- `fault_level`
- `manual_recovery_required`

## 2. 当前分级规则

### `PROTECT`

- `cell_ov`
- `cell_uv`
- `chg_oc`
- `dsg_oc`
- `chg_ot`
- `chg_ut`
- `dsg_ot`
- `dsg_ut`

含义：

- 保护动作立即生效
- 故障恢复后允许自动退出

### `LATCH`

- `short_circuit`

含义：

- 保护动作生效
- 要求人工恢复或上位机确认后再重新开放

### `FATAL`

- `afe_comm_lost`
- `sensor_fault`

含义：

- 默认按最高安全等级处理
- 不应继续以“正常保护板”身份对外运行

## 3. 当前还没完成

- `warn` 级暂未细化
- 不同故障的人工恢复条件还没拆开
- `Sci_Upper` 还没把 `fault_level` 暴露出去
- 事件日志还没把“恢复原因”单独记录

## 4. 下一步建议

1. 给 `warn/protect/latch/fatal` 绑定统一告警码
2. 区分“自动恢复”“上位机清故障”“掉电恢复”
3. 把故障分级映射到协议页和事件记录
