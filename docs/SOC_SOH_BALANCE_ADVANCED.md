# `SOC / SOH / 均衡` 深化策略

## 1. 本轮改动目标

这轮不是重写算法，而是在模板现有骨架上补“更接近量产习惯”的约束：

- `SOC` 不再只用一条 `OCV` 曲线
- `SOH` 不再见到 full-empty 就学习
- 均衡不再无限并发

## 2. `SOC`

当前实现位置：

- [bms_policy_soc.c](/Users/cs/Downloads/work/todo/030-309-template/bms-baremetal-template/src/policy/bms_policy_soc.c)

新增规则：

- 通过参数特征区分 `LFP / NCM`
- `LFP / NCM` 使用不同 `OCV-SOC` 表
- 满充锚点要求同时满足：
  - `charger_present`
  - 单体达到 full anchor
  - 电流足够小
  - 压差足够小
- 放空锚点要求小电流末端，不再只看“正在放电”
- 长静置时提高 `OCV` 修正权重

## 3. `SOH`

当前实现位置：

- [bms_policy_soh.c](/Users/cs/Downloads/work/todo/030-309-template/bms-baremetal-template/src/policy/bms_policy_soh.c)

新增规则：

- 只有在有效学习窗口内才更新 learned capacity
- 当前有效窗口至少要求：
  - 样本有效
  - 有温度数据
  - 温度在合理区间
  - 电流不过大

目的：

- 避免异常倍率、异常温度、明显动态工况把 `SOH` 学坏

## 4. 均衡

当前实现位置：

- [bms_policy_balance.c](/Users/cs/Downloads/work/todo/030-309-template/bms-baremetal-template/src/policy/bms_policy_balance.c)

新增规则：

- 温度过高或过低时禁止均衡
- 限制并行均衡通道数

当前默认：

- 最多同时均衡 `2` 串

## 5. 仍未完成

- `SOC` 还没有真正外挂 chemistry 专属资源表
- `SOH` 还没有循环老化模型
- 均衡还没有黑名单与温升恢复延迟
