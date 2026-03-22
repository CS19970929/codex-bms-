# 项目桥接目录说明

这个目录用于放“具体项目”对模板的桥接实现，不属于模板核心。

推荐内容：

- `bms_board_project.c`
- `bms_sh367309_bridge_project.c`
- `bms_protocol_sci_project.c`

当前已经提供两个示例：

- [bms_sh367309_bridge_project_example.c](/Users/cs/Downloads/work/todo/030-309-template/bms-baremetal-template/project_port/bms_sh367309_bridge_project_example.c)
- [bms_sh367309_bridge_reference.c](/Users/cs/Downloads/work/todo/030-309-template/bms-baremetal-template/project_port/bms_sh367309_bridge_reference.c)

其中 `reference` 版本直接面向当前工作区内已有的 `SH367309` 工程符号，目的是作为实际接线参考，但它仍然只存在于模板目录中，不修改原工程。

原则：

- 模板核心不改
- 具体项目差异都落在这里
- 后续切换到其他项目时，优先替换本目录文件
