# 多协议通讯架构

## 目标

本模板的通讯层不直接把 `UART/RS485`、帧格式、协议地址映射、BMS 核心逻辑耦合在一起，而是按以下层级拆分：

- `Board/BSP`
  - 负责 `UART`、`RS485 DE`、中断接收、字节发送
- `Comm`
  - 负责字节流缓存、分帧、协议分发
- `Protocol Registry`
  - 负责多协议注册、探测、调度
- `Protocol Adapter`
  - 负责某个协议的帧格式与 `BmsContext/BmsConfig` 的映射
- `Core`
  - 负责保护、均衡、`SOC`、`SOH`、低功耗，不关心串口细节

## 当前实现

### 1. 板级字节接口

文件：
- `src/app/bms_board.h`
- `project_port/bms_board_stm32f0_stdperiph_project.c`

接口：
- `bool BmsBoard_CommReadByte(uint8_t *byte);`
- `bool BmsBoard_CommWrite(const uint8_t *data, uint16_t length);`

说明：
- `BmsBoard_CommReadByte()` 从 `RX ring buffer` 取 1 个字节
- `BmsBoard_CommWrite()` 在真实目标上负责拉高 `RS485 DE`、阻塞发送、等待 `TC`、再拉低 `DE`
- 这样上层 `Comm/Protocol` 不需要关心 `USART` 寄存器

### 2. 通讯分发层

文件：
- `src/comm/bms_comm.h`
- `src/comm/bms_comm.c`

职责：
- 保存 `BmsContext/BmsConfig` 指针
- 持续从 `Board` 取字节
- 对齐帧头
- 计算当前帧期望长度
- 组一帧后交给 `Protocol Registry`
- 把响应帧写回串口

当前实现是单串口、可多协议注册。

当前还增加了通讯统计接口：
- `BmsComm_GetStats()`
- `BmsComm_ResetStats()`

统计项包括：
- `rx_bytes`
- `rx_frames_ok`
- `rx_frames_drop`
- `rx_unknown_proto`
- `tx_frames`
- `tx_bytes`

### 3. 协议注册层

文件：
- `src/protocol/bms_protocol_if.h`
- `src/protocol/bms_protocol_registry.h`
- `src/protocol/bms_protocol_registry.c`

统一协议接口：
- `detect(frame, frame_len)`
- `handle(ctx, cfg, frame, frame_len, response, response_capacity, response_len)`

约束：
- 新增客户协议时，不改 `bms_comm.c`
- 只新增一个协议驱动，并在 registry 注册

### 4. SCI 帧适配层

文件：
- `src/protocol/bms_protocol_sci_frame.h`
- `src/protocol/bms_protocol_sci_frame.c`
- `src/protocol/bms_protocol_sci.c`

分工：
- `bms_protocol_sci_frame.c`
  - 处理帧头、长度、checksum、读写命令
- `bms_protocol_sci.c`
  - 处理地址读写、控制命令、参数页

当前模板 `SCI frame` 已切换到和旧项目一致的主干风格：
- `slave addr`
- `function code`
- `register address/count`
- `CRC16RTU`

当前仍然是模板实现，不是把旧工程整个 `Sci_Upper.c` 原样搬过来；但帧层主干已经对齐，后续只需要继续补细节地址和异常策略。

当前已补齐的行为细节：
- `0x03 / 0x06 / 0x10` 基本请求格式
- `CRC16RTU`
- `exception response`
- 广播地址 `0x00` 的写请求支持“执行但不回包”
- 帧层已区分：
  - 地址非法
  - 数据非法
  - 无权限
  - 命令非法

当前 `0x10` 的额外限制：
- 只允许写参数页
- 不允许写控制命令区
- 不允许跨页写
- `byte_count` 必须等于 `reg_count * 2`
- 当前允许的多寄存器写页：
  - `0x2100` 保护参数页
  - `0x2200` 其他参数页

### 5. 客户协议示例层

文件：
- `src/protocol/bms_protocol_customer_frame.h`
- `src/protocol/bms_protocol_customer_frame.c`

说明：
- 这是一个模板级“第二协议示例”
- 目的不是定义最终客户协议，而是证明当前架构已经支持多协议并存
- 当前内置两个示例命令：
  - `HELLO`
  - `STATUS`

它的价值在于：
- 后续新增客户协议时，可以直接复制这个文件改协议头、长度、校验和命令解析
- 不需要再重做 `registry/comm/board`

## 当前 SCI 帧格式

### 请求帧

- Byte0: `slave addr`
  - `0x01` 从机
  - `0x00` 广播
- Byte1: `function`
  - `0x03` 读寄存器
  - `0x06` 写单寄存器
  - `0x10` 写多寄存器
- 后续字段按 `Modbus RTU` 风格组织
- Last2: `CRC16RTU low`
- Last1: `CRC16RTU high`

`CRC` 规则：
- `CRC16RTU`
- 低字节在前，高字节在后

### 响应帧

- `0x03` 正常响应：
  - `addr + 0x03 + byte_count + data + crc`
- `0x06` 正常响应：
  - 原样回显 `addr + 0x06 + reg + value + crc`
- `0x10` 正常响应：
  - 回显 `addr + 0x10 + start_addr + reg_count + crc`
- 异常响应：
  - `addr + (function | 0x80) + error + crc`

## 如何新增客户协议

### 推荐步骤

1. 复制 `src/protocol/bms_protocol_customer_frame.c` 为新协议文件
2. 修改 `SOF / length / checksum / cmd`
3. 实现一个 `BmsProtocolDriver`
4. 在 `BmsProtocolRegistry_RegisterBuiltin()` 中注册
5. 如果协议本身还有寄存器层，再单独拆出 `bms_protocol_customer_xxx.c`

### 不建议做法

- 不要把客户协议直接写进 `project_port/bms_board_stm32f0_stdperiph_project.c`
- 不要在 `UART IRQ` 里做协议解析
- 不要在 `BmsApp` 或策略层里写通讯分支
- 不要让不同协议直接操作寄存器全局变量

## 后续建议

当前框架已经支持“多协议并存”的结构，但还可以继续增强：

- 增加 `protocol priority`
- 增加帧超时和粘包处理
- 增加串口发送队列，避免阻塞发送过久
- 增加 `Modbus RTU / 客户私有协议 / BLE透传协议` 的并存示例
- 增加更细的统计项：`rx_crc_err / rx_timeout / tx_fail`
- 增加权限隔离：工厂协议、客户协议、只读协议分层

## 结论

当前模板的串口通讯已从“只有 UART 骨架”推进到“板级字节接口 + 分帧层 + 多协议注册层 + SCI 帧适配层”的状态。

这意味着后续新增客户协议时，不需要改：
- `BMS` 核心策略
- `AFE` 驱动
- `UART` 底层驱动

只需要在协议层新增适配器并注册即可。
