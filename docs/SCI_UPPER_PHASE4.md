# `Sci_Upper` 第四阶段迁移

## 1. 本轮目标

把协议层从“只迁了几页”推进到“地址空间骨架基本完整”。

当前主要文件：

- [bms_protocol_sci.c](/Users/cs/Downloads/work/todo/030-309-template/bms-baremetal-template/src/protocol/bms_protocol_sci.c)
- [bms_protocol_sci.h](/Users/cs/Downloads/work/todo/030-309-template/bms-baremetal-template/src/protocol/bms_protocol_sci.h)
- [bms_protocol_sci_map.h](/Users/cs/Downloads/work/todo/030-309-template/bms-baremetal-template/src/protocol/bms_protocol_sci_map.h)
- [bms_protocol_sci_map.c](/Users/cs/Downloads/work/todo/030-309-template/bms-baremetal-template/src/protocol/bms_protocol_sci_map.c)

## 2. 新增的地址页

### `0xC000`

LCD/概要页，当前已映射：

- pack voltage
- current
- `SOC`
- `SOH`
- cell delta
- temp max
- power state
- run state

### `0xC001`

故障/RTC 页，当前已映射：

- `fault_level`
- `manual_recovery_required`
- uptime
- event log count
- 最新事件摘要

### `0xC002`

标识页，当前已映射：

- serial number words

### `0xC008`

事件记录页，当前已映射：

- 最近事件队列的摘要
- 每条事件占 `4 words`

### `0x2000`

校准页，当前是模板占位：

- 电压/电流校准默认值
- current deadband

### `0x2300`

通讯附加页，当前是模板占位：

- slave addr
- baudrate
- channel enable

## 3. 新增的协议能力

- `BmsProtocolSci_GetAccess()`
- `RO / RW / NONE` 访问分类
- `0xFFF0 / 0xFFF1 / 0xFFF2` 按锚点返回整段 identity words

当前策略：

- `0x2000 / 0x2100 / 0x2200` 为 `RW`
- `0x2300 / 0xC000 / 0xC001 / 0xC002 / 0xD000+` 为 `RO`

## 4. 仍未完成

- `0xC008` 事件记录全量页
- `0xFFFD` Flash connect 交互
- `0x2000` 真校准参数全集
- `0x2300` 真通讯参数读写
- `0xC002` 系列模式与完整 SN/version 结构
- 旧工程所有细粒度地址的一一对照

## 5. 当前价值

到这一步，模板协议层已经不再是“几个点状地址能读”，而是：

- `RO/RW` 边界已固定
- 关键页锚点已建好
- 运行数据、参数、身份、事件、概要信息都有落点
