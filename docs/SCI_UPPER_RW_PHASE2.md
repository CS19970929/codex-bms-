# Sci_Upper 第二阶段迁移

## 已新增能力

当前模板协议层除了：

- `0xD000` 运行态首页
- `0xD100` 单体页

还新增了：

- `0xD200` 温度/温故障页
- `0x2100` 保护参数页读写骨架
- `0x2200` 其他参数页读写骨架

## 当前读写范围

### `0x2100` 保护参数

当前已编码：

- cell OV threshold / release
- cell UV threshold / release
- charge/discharge OT/UT threshold / release

### `0x2200` 其他参数

当前已编码：

- balance start / delta / release
- sleep delay
- idle delay
- nominal capacity
- design capacity
- soh floor
- current deadband

## 迁移原则

第二阶段仍然只做“模板闭环需要的参数”，不急于一次性把旧工程所有地址全部复制过来。

