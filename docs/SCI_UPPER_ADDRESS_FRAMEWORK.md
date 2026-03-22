# Sci_Upper 地址兼容框架

## 1. 设计目标

目标不是重写一份新的协议地址体系，而是保留旧地址锚点，逐步把旧实现迁移到模板数据模型。

## 2. 当前模板中已保留的关键地址锚点

定义文件：

- [bms_protocol_sci_map.h](/Users/cs/Downloads/work/todo/030-309-template/bms-baremetal-template/src/protocol/bms_protocol_sci_map.h)

当前已固定的页起始地址：

- `0x2000`：校准区
- `0x2100`：保护参数区
- `0x2200`：其他参数区
- `0x2300`：扩展参数区
- `0xC000`：LCD/运行快照区
- `0xD000`：运行态只读区
- `0xD100`：单体数据只读区
- `0xD200`：后续只读扩展区
- `0xFFF0~0xFFF2`：SN / HW / SW 版本

## 3. 当前已打通的只读映射

实现文件：

- [bms_protocol_sci.c](/Users/cs/Downloads/work/todo/030-309-template/bms-baremetal-template/src/protocol/bms_protocol_sci.c)

当前已经打通：

### `0xD000` 运行态首页

目前已迁移的前 10 个字：

- `0`：pack voltage
- `1`：current
- `2`：temp max
- `3`：SOC
- `4`：SOH
- `5`：cell max
- `6`：cell min
- `7`：cell delta
- `8`：balance mask
- `9`：fault word0

### `0xD100` 单体页

当前映射：

- `0~31`：cell voltage array

## 4. 迁移策略

建议按下面顺序把旧地址一段段迁过来：

1. 运行态只读页
2. 单体页
3. 温度页
4. 故障页
5. 参数读写页
6. 动作命令页

## 5. 原则

- 页起始地址不改
- 旧偏移语义逐步补齐
- 协议层只访问模板模型
- 具体写入动作最终下发到模板控制入口

