# Sci_Upper 迁移规划

## 1. 目标

将原工程中的 `Sci_Upper` 从“协议 + 地址 + 业务直连”结构，迁移为：

- 协议解析层
- 地址映射层
- 模板数据模型读写层

同时满足一个硬约束：

- 原地址定义不变

## 2. 推荐迁移顺序

### 第一步：只迁移只读快照

先把最核心的只读运行数据接到模板快照：

- pack voltage
- current
- temp max
- SOC
- SOH
- cell max/min/delta
- balance mask
- fault word

对应模板入口：

- [bms_protocol_snapshot.c](/Users/cs/Downloads/work/todo/030-309-template/bms-baremetal-template/src/protocol/bms_protocol_snapshot.c)

### 第二步：迁移参数读写

将原来的保护参数、均衡参数、休眠参数、SOC 参数写入，逐步改为写 `BmsConfig` 或项目配置结构。

### 第三步：迁移动作命令

将以下命令改为调用模板控制入口，而不是协议层直接改业务变量：

- MOS on/off
- clear fault
- reset parameters
- set SOC
- flash connect

## 3. 当前模板给出的协议入口

- [bms_protocol_sci.c](/Users/cs/Downloads/work/todo/030-309-template/bms-baremetal-template/src/protocol/bms_protocol_sci.c)
- [bms_protocol_snapshot.c](/Users/cs/Downloads/work/todo/030-309-template/bms-baremetal-template/src/protocol/bms_protocol_snapshot.c)

## 4. 原则

- 地址兼容优先
- 协议层不允许直接依赖 AFE 寄存器
- 协议层不允许直接做保护或均衡判决
- 协议层只访问：
  - `BmsContext`
  - `BmsConfig`
  - 项目参数存储层

