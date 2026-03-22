# 下一阶段任务

## 已完成

- 独立项目目录
- 独立 Git
- 模板核心分层
- AFE 抽象
- 调度层
- 低功耗 / SOC / SOH / 均衡基础策略
- `SH367309` 桥接接口
- 构建文件

## 下一阶段建议

### 1. `Sci_Upper` 保地址接入

目标：

- 不改地址定义
- 用模板数据模型重做读写映射

### 2. STM32F0 真板级端口

目标：

- `SysTick`
- `USART/RS485`
- `IWDG`
- `GPIO`

### 3. 其他 AFE 真实桥接

- `SH367305`
- `SH3673520`
- `bq76940`

### 4. 回放测试

- OV / UV
- OCC / OCD / SCD
- sleep / wake
- balance gating
- SOC correction

