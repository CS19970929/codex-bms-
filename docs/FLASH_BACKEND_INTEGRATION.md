# Flash Backend 接入说明

## 1. 当前实现

模板已经新增了 Flash backend 端口文件：

- [bms_nvram_flash_port.h](/Users/cs/Downloads/work/todo/030-309-template/bms-baremetal-template/src/storage/bms_nvram_flash_port.h)
- [bms_nvram_flash_port_stub.c](/Users/cs/Downloads/work/todo/030-309-template/bms-baremetal-template/src/storage/bms_nvram_flash_port_stub.c)

当前它还是 stub，但接口已经固定：

- `BmsNvramFlash_GetBackend()`
- `BmsNvramFlash_GetLayout()`

## 2. 推荐页布局

默认示例布局：

- `slot0 = 0x08007800`
- `slot1 = 0x08007C00`
- `page_size = 0x400`

这只是模板示例，必须按你最终芯片容量和链接脚本调整。

## 3. 项目接入步骤

1. 把 `slot0/slot1/page_size` 调整为真实 Flash 页面
2. 用 `STM32F0xx_StdPeriph_Driver` 完成页擦除和半字写入
3. 在启动时调用：

`BmsNvram_SetBackend(BmsNvramFlash_GetBackend());`

4. 再调用 `BmsApp_Init(...)`

## 4. 真实写入时必须注意

- 先校验页是否空闲
- 擦除前关中断窗口要可控
- 写入后立即回读校验
- 避免高频保存导致寿命损耗
- 不要让参数写入和故障瞬态写入抢占同一页

## 5. 当前还没实现

- 真正的 `FLASH_Unlock / Erase / Program`
- 写失败回滚
- 掉电中断恢复
- 事件日志落盘
