#include "bms_nvram_flash_port.h"

/*
 * Project-side flash backend.
 *
 * Host build keeps a safe no-op implementation.
 * Real target build can enable BMS_USE_STM32F0_STDPERIPH to get a concrete
 * STM32F0xx_StdPeriph_Driver based implementation.
 * Upper layers already use the generic BmsNvram backend abstraction.
 */

#define BMS_NVRAM_FLASH_SLOT0_ADDR 0x08007800UL
#define BMS_NVRAM_FLASH_SLOT1_ADDR 0x08007C00UL
#define BMS_NVRAM_FLASH_PAGE_SIZE  0x400UL

#if defined(BMS_USE_STM32F0_STDPERIPH)

#include "stm32f0xx.h"
#include "stm32f0xx_flash.h"

#define BMS_NVRAM_FLASH_TIMEOUT 0x0001FFFFUL

static uint32_t BmsNvramFlash_SlotAddr(uint8_t slot)
{
    return (slot == 0U) ? BMS_NVRAM_FLASH_SLOT0_ADDR : BMS_NVRAM_FLASH_SLOT1_ADDR;
}

static bool BmsNvramFlash_ReadSlot(uint8_t slot, BmsNvramImage *image)
{
    const BmsNvramImage *flash_image;

    if ((slot > 1U) || (image == 0))
    {
        return false;
    }

    flash_image = (const BmsNvramImage *)(uintptr_t)BmsNvramFlash_SlotAddr(slot);
    *image = *flash_image;
    return true;
}

static bool BmsNvramFlash_WriteSlot(uint8_t slot, const BmsNvramImage *image)
{
    uint32_t addr;
    const uint16_t *src;
    uint16_t i;

    if ((slot > 1U) || (image == 0) || (sizeof(BmsNvramImage) > BMS_NVRAM_FLASH_PAGE_SIZE))
    {
        return false;
    }

    addr = BmsNvramFlash_SlotAddr(slot);
    src = (const uint16_t *)image;

    FLASH_Unlock();
    if (FLASH_ErasePage(addr) != FLASH_COMPLETE)
    {
        FLASH_Lock();
        return false;
    }

    for (i = 0U; i < (uint16_t)(sizeof(BmsNvramImage) / sizeof(uint16_t)); ++i)
    {
        if (FLASH_ProgramHalfWord(addr + ((uint32_t)i * 2U), src[i]) != FLASH_COMPLETE)
        {
            FLASH_Lock();
            return false;
        }
        if (FLASH_WaitForLastOperation(BMS_NVRAM_FLASH_TIMEOUT) != FLASH_COMPLETE)
        {
            FLASH_Lock();
            return false;
        }
    }

    FLASH_Lock();
    return true;
}

#else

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

#endif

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
