# Sci_Upper 第三阶段推进

## 本阶段目标

在保持旧地址锚点不变的前提下，继续补协议层迁移底座：

- 版本 / SN 页
- 更多运行态 / 故障扩展页
- 项目侧板级口的真实落点

## 当前已新增

### 1. 版本与标识层

- [bms_identity.h](/Users/cs/Downloads/work/todo/030-309-template/bms-baremetal-template/src/protocol/bms_identity.h)
- [bms_identity.c](/Users/cs/Downloads/work/todo/030-309-template/bms-baremetal-template/src/protocol/bms_identity.c)

当前已经给出默认：

- serial number
- hardware version
- software version

并且已经映射到：

- `0xFFF0`
- `0xFFF1`
- `0xFFF2`

### 2. 协议层继续保持原则

- 地址不变
- 数据来自模板模型
- 身份信息来自模板 identity 层

## 下一步建议

继续补：

- `0xC000` 页的 LCD/概要页
- `0xD200` 之后的故障扩展页
- 项目侧 identity 持久化来源

