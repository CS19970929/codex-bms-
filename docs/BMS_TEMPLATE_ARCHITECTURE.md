# 保护板 BMS 裸机软件模板架构说明

## 1. 目标与边界

本模板面向保护板类 BMS，目标是建立一套可长期复用的 `STM32F0xx_StdPeriph_Driver + 裸机` 软件骨架，用于后续快速切换不同 AFE 芯片和不同项目参数，而不是继续在单一项目代码上堆叠逻辑。

当前设计边界：

- MCU 基线固定为 `STM32F0xx_StdPeriph_Driver`
- 调度模型固定为裸机协作式调度，不引入 RTOS
- `Sci_Upper` 现有地址定义视为上位机协议契约，后续接入时不修改地址常量
- AFE 需要兼容：
  - `SH367305`
  - `SH367309`
  - `SH3673520`
  - `bq76940`
- 外部参考工程中的 `HAL`、`RTOS` 仅用于提炼逻辑，不直接迁移框架

## 2. 行业主流保护板软件逻辑

主流保护板软件通常遵循如下主链路：

1. `AFE/ADC` 周期采样
2. 构建统一测量模型
3. 安全判决
4. 执行器仲裁
5. 状态估计
   - `SOC`
   - `SOH`
6. 均衡策略
7. 低功耗策略
8. 通讯映射

### 2.1 核心共识

- `AFE 驱动` 只负责寄存器和原始采样，不负责系统总控。
- `保护/均衡/休眠/MOS/通讯` 必须由主控统一仲裁。
- `SOC` 推荐采用 `Coulomb counting + OCV correction` 融合方式。
- `SOH` 在保护板里通常低频更新，用于容量衰减、寿命和维护分析。
- `均衡` 必须受压差、温度、最低单体电压、充放电状态、休眠状态共同约束。
- `低功耗` 必须是系统级状态机，而不是单个函数。

## 3. 参考工程梳理结论

### 3.1 当前 `SH367309` 工程

优点：

- 已经是 `STM32F0xx_StdPeriph_Driver`
- 有成熟 `Sci_Upper` 协议地址空间
- 已有 `SOC / Fault / Sleep / Balance` 等模块
- 已有 `SH367309` 驱动基础

问题：

- 驱动、业务、协议耦合偏深
- `Sci_Upper` 同时承担协议解析、参数写入、业务触发，职责过重
- 切换其他 AFE 时改动面大

### 3.2 `ch573-bms-master`

可借鉴点：

- 软件保护链路直接
- MOS 动作明确
- 压差保护和恢复判据清楚

### 3.3 `BMS_freertos版本`

可借鉴点：

- `monitor / protect / energy / info / comm` 分层比传统单文件工程更清晰
- `bq76940` 的硬件告警和软件保护边界较清楚

局限：

- 基于 `HAL + RTOS`
- 不适合直接迁移

### 3.4 `SH3673520` 官方 Demo

可借鉴点：

- AFE 模式切换接口清晰
- fault flag 清除与恢复机制清楚
- 均衡接口边界较明确

## 4. 模板总体分层

### 4.1 `BSP / MCU Abstraction`

职责：

- clock
- GPIO
- UART / RS485
- timer tick
- ADC
- EEPROM / Flash
- watchdog

### 4.2 `AFE Adapter Layer`

职责：

- 封装不同 AFE 芯片
- 输出统一采样结构
- 输出统一 fault 位
- 提供统一 MOS / balance / mode control 接口

### 4.3 `Core Data Model`

职责：

- 保存统一测量值、状态值、故障位、配置值
- 作为通讯层和控制层的共同数据源

### 4.4 `Policy / Algorithm`

职责：

- protection policy
- SOC policy
- SOH policy
- balance policy
- low power policy

### 4.5 `Application / Protocol`

职责：

- 组织周期任务
- 调度采样和控制
- 将内部数据模型映射到协议层

## 5. 周期任务建议

推荐周期：

- `10ms`
  - 喂狗
  - 串口状态推进
  - 快速 fault state machine
- `100ms`
  - 采样刷新
  - 软件保护判决
  - MOS 仲裁
  - 低功耗状态判断
- `500ms`
  - SOC 更新
  - 均衡策略
  - 通讯快照更新
- `1s`
  - SOH 更新
  - 事件日志
  - 参数落盘

## 6. 低功耗策略

建议采用四态：

- `ACTIVE`
- `IDLE`
- `SLEEP`
- `SHIP`

进入条件必须同时考虑：

- 电流静置
- 通讯静默
- 无故障恢复动作
- 无均衡运行
- 无充放电状态

唤醒源建议统一管理：

- charger insert
- load detect
- key
- UART / 485 activity
- AFE alert / fault

## 7. SOC / SOH 策略

### 7.1 SOC

- 主路径：`Coulomb counting`
- 修正路径：静置 `OCV-SOC`
- 工程补偿：
  - 零漂校正
  - 小电流死区
  - 满充校正
  - 欠压校正

### 7.2 SOH

模板阶段建议优先实现：

- `throughput Ah`
- `cycle count`
- `learned full capacity ratio`

高级版本再扩：

- 动态内阻退化
- 热老化模型

## 8. 均衡策略

均衡模块建议独立于 AFE 驱动。

启动条件建议：

- 总开关允许
- 无保护故障
- 非休眠
- 最低单体电压高于阈值
- 单体压差高于阈值
- 温度处于允许范围
- 充电或静置状态满足配置

执行策略建议：

- 分组轮询
- 测量窗口避让
- 单次运行时长限制
- 压差下降后退出

## 9. `Sci_Upper` 接入原则

- 地址定义保持不变
- 协议解析与业务策略分离
- 协议层只读/写统一配置和统一数据模型
- 不允许协议层直接改 AFE 寄存器流程

## 10. 当前模板代码内容

当前模板已经落下：

- 通用类型与配置模型
- 统一 `AFE` 抽象接口
- `SH367309` 适配模板
- 保护、均衡、SOC、SOH、低功耗基础策略
- 应用层周期任务骨架

## 11. 后续建议

建议下一步继续做三件事：

1. 增加 `SH367305 / SH3673520 / bq76940` 适配文件
2. 增加 `Sci_Upper` 数据映射适配层
3. 增加 host-side 回放测试

