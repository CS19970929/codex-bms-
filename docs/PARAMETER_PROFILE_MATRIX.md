# 参数模板矩阵

## 1. 目的

模板不能只给一套默认阈值。要想后续快速切项目，至少要先把“按 chemistry / 串数 / 容量”的默认参数模板固定下来。

当前参数模板实现入口：

- [bms_param_profile.h](/Users/cs/Downloads/work/todo/030-309-template/bms-baremetal-template/src/core/bms_param_profile.h)
- [bms_param_profile.c](/Users/cs/Downloads/work/todo/030-309-template/bms-baremetal-template/src/core/bms_param_profile.c)

## 2. 当前已内置模板

### `LFP 16S 100Ah`

- 适合标准 48V 铁锂保护板
- 作为模板默认配置

### `LFP 15S 30Ah`

- 适合轻型两轮/小型储能类场景
- 均衡和容量参数更保守

### `NCM 13S 20Ah`

- 适合三元体系小容量包
- `OV/UV`、均衡起始点和 `SOC` 锚点明显不同于 `LFP`

## 3. 当前能力边界

已经实现：

- 参数模板注册
- 默认模板选择
- 主控启动时加载默认模板
- 之后再由 `nvram` 覆盖

还没实现：

- 通过协议在线切模板
- 按项目产线自动注入模板
- `OCV-SOC` 表按 chemistry 单独挂载
- 温度补偿曲线

## 4. 下一步建议

1. 把你的真实项目按 `LFP / NCM` 和串数分类
2. 每类沉淀一份冻结参数模板
3. 再把 `SOC OCV table` 从阈值模板里拆成独立资源
