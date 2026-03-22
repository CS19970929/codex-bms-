# 构建与移植说明

## 1. 当前模板的定位

该模板当前提供两类构建形态：

- `host` 语法/结构验证
- `project` 工程接入基线

其中：

- `host` 目标用于快速验证模板核心是否自洽
- `project` 目标用于后续接入你的真实 STM32F0 工程

## 2. 当前提供的构建文件

- [CMakeLists.txt](/Users/cs/Downloads/work/todo/030-309-template/bms-baremetal-template/CMakeLists.txt)

当前 `CMakeLists.txt` 主要用于：

- 组织模板核心源码
- 构建主机侧检查目标
- 管理项目侧端口文件

## 3. AFE 选择方式

模板默认 AFE 选择定义在：

- [bms_project_cfg.h](/Users/cs/Downloads/work/todo/030-309-template/bms-baremetal-template/src/core/bms_project_cfg.h)

当前默认：

- `BMS_AFE_SH367309`

后续切换时，优先只改这里，不要改上层控制逻辑。

## 4. 项目移植建议

建议移植顺序如下：

1. 接入 `STM32F0xx_StdPeriph_Driver`
2. 实现项目侧 `bms_board_project.c`
3. 实现项目侧 `bms_sh367309_bridge_project.c`
4. 验证 `AFE sample -> BmsContext`
5. 验证 `protect -> MOS`
6. 验证 `sleep/wake`
7. 最后接 `Sci_Upper` 地址映射

## 5. 关于 `reference bridge`

当前模板中已经提供：

- [bms_sh367309_bridge_reference.c](/Users/cs/Downloads/work/todo/030-309-template/bms-baremetal-template/project_port/bms_sh367309_bridge_reference.c)

作用：

- 直接引用当前工作区现有 `SH367309` 工程中的头文件和符号
- 作为真实项目桥接参考

注意：

- 该文件默认不纳入 host 校验目标
- 真实构建时需要补全原项目 include path 和依赖源文件

## 6. 后续建议

下一阶段建议继续做：

- 增加 STM32F0 项目侧 BSP 真实实现
- 增加 `Sci_Upper` 地址表映射骨架
- 增加 `SH3673520 / bq76940` 桥接接口头文件

