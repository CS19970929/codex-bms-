#include "bms_nvram_flash_port.h"

/*
 * Project-side flash backend stub.
 *
 * Replace the two callbacks below with real STM32F0 flash page read/write logic.
 * Upper layers already use the generic BmsNvram backend abstraction.
 */

#define BMS_NVRAM_FLASH_SLOT0_ADDR 0x08007800UL
#define BMS_NVRAM_FLASH_SLOT1_ADDR 0x08007C00UL
#define BMS_NVRAM_FLASH_PAGE_SIZE  0x400UL

static bool BmsNvramFlash_ReadSlot(uint8_t slot, BmsNvramImage *image)
{
    (void)slot;
    (void)image;
    return false;
}

static bool BmsNvramFlash_WriteSlot(uint8_t slot, const BmsNvramImage *image)
{
    (void)slot;
    (void)image;
    return false;
}

static const BmsNvramBackend g_bms_nvram_flash_backend = {
    BmsNvramFlash_ReadSlot,
    BmsNvramFlash_WriteSlot
};

static const BmsNvramFlashLayout g_bms_nvram_flash_layout = {
    BMS_NVRAM_FLASH_SLOT0_ADDR,
    BMS_NVRAM_FLASH_SLOT1_ADDR,
    BMS_NVRAM_FLASH_PAGE_SIZE
};

const BmsNvramBackend *BmsNvramFlash_GetBackend(void)
{
    return &g_bms_nvram_flash_backend;
}

const BmsNvramFlashLayout *BmsNvramFlash_GetLayout(void)
{
    return &g_bms_nvram_flash_layout;
}
