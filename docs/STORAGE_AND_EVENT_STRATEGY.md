# 存储与事件策略

## 1. 当前实现

当前模板已经把“保存参数”和“事件追溯”从单纯概念推进到代码层：

- [bms_nvram.h](/Users/cs/Downloads/work/todo/030-309-template/bms-baremetal-template/src/storage/bms_nvram.h)
- [bms_nvram.c](/Users/cs/Downloads/work/todo/030-309-template/bms-baremetal-template/src/storage/bms_nvram.c)
- [bms_event_log.h](/Users/cs/Downloads/work/todo/030-309-template/bms-baremetal-template/src/storage/bms_event_log.h)
- [bms_event_log.c](/Users/cs/Downloads/work/todo/030-309-template/bms-baremetal-template/src/storage/bms_event_log.c)

## 2. `nvram` 当前策略

已经实现：

- 双槽位镜像
- `sequence` 递增
- `CRC32`
- backend 抽象
- 默认 RAM backend
- `STM32F0xx_StdPeriph_Driver` Flash 写入骨架

含义是：

- host 测试时用 RAM backend
- 真实项目里只需要补 `Flash read/write slot`
- 上层 `BmsApp` 不需要改

## 3. 事件日志当前策略

已经实现：

- 环形缓冲区
- fault 触发/恢复边沿记录
- power state 变化记录
- balance mask 变化记录
- 启动事件记录
- 事件日志镜像导入导出

当前目标不是做最终黑匣子，而是先把事件模型固定住。

## 4. 还没完成

- 事件落盘
- 上下电原因记录
- 清故障原因记录
- 参数修改日志
- 产测事件记录

## 5. 后续建议

1. 先补 `Flash backend`
2. 再补事件落盘和最近 N 次保护快照
3. 最后再把事件映射到 `Sci_Upper`
