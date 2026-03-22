# 事件日志持久化说明

## 1. 当前能力

事件日志已经不再只是 RAM 内部环形缓冲区，现在还具备镜像导入导出能力：

- [bms_event_log.h](/Users/cs/Downloads/work/todo/030-309-template/bms-baremetal-template/src/storage/bms_event_log.h)
- [bms_event_log.c](/Users/cs/Downloads/work/todo/030-309-template/bms-baremetal-template/src/storage/bms_event_log.c)

新增接口：

- `BmsEventLog_Export()`
- `BmsEventLog_Import()`

## 2. 这意味着什么

这层的意义不是“事件已经自动存 Flash”，而是：

- 事件结构已经固定
- 可以把当前环形日志打包成镜像
- 后续可与 `Flash backend` 或 EEPROM backend 直接对接

## 3. 推荐落地方式

建议单独给事件日志一页或一组页，不要和参数页混写。

推荐顺序：

1. 导出 `BmsEventLogImage`
2. 计算镜像 CRC
3. 写入事件页
4. 上电后先校验，再导入

## 4. 还没完成

- 事件镜像 CRC
- 事件页版本管理
- 最近 N 次保护快照
- 分级事件索引
