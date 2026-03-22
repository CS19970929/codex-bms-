# 参数持久化策略

## 目标

模板中的参数不能在每次协议写入后立刻做 `Flash erase/program`，否则：

- 容易造成高频擦写
- 串口连续调参时体验差
- 掉电边界更难控制

因此当前模板采用：

- 写入即时生效
- 持久化延时提交

## 当前实现

相关文件：

- [bms_nvram.h](/Users/cs/Downloads/work/todo/030-309-template/bms-baremetal-template/src/storage/bms_nvram.h)
- [bms_nvram.c](/Users/cs/Downloads/work/todo/030-309-template/bms-baremetal-template/src/storage/bms_nvram.c)
- [bms_protocol_sci.c](/Users/cs/Downloads/work/todo/030-309-template/bms-baremetal-template/src/protocol/bms_protocol_sci.c)
- [bms_app.c](/Users/cs/Downloads/work/todo/030-309-template/bms-baremetal-template/src/core/bms_app.c)

机制如下：

- 当 `SCI` 成功写入以下内容时：
  - `0x2100` 保护参数页
  - `0x2200` 其他参数页
  - `0x1005 SET_ONCE_SOC`
- 不会立刻 `Save`
- 而是调用 `BmsNvram_RequestDeferredSave()`

后台服务：

- `BmsApp_Task1s()` 每秒调用 `BmsNvram_ServiceDeferred(...)`
- 默认延时窗口为 `5000ms`
- 在窗口内如果继续调参，只维持一次待保存状态
- 到期后统一保存一次

## 当前收益

- 降低 `Flash` 擦写频率
- 支持串口连续调参
- 参数改完后几秒内仍可落盘
- 实现简单，适合作为模板默认策略

## 当前边界

- 还没有做“最后一次写入后重新计时”的更激进节流
- 还没有区分“关键参数立即保存”和“普通参数延时保存”
- 还没有掉电保持中的事务型保护

## 建议后续方向

1. 将延时窗口做成可配置参数
2. 引入“保存原因”统计
3. 在真实 `Flash backend` 上加写失败计数和重试策略
