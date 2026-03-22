#ifndef BMS_NVRAM_FLASH_PORT_H
#define BMS_NVRAM_FLASH_PORT_H

#include "bms_nvram.h"

typedef struct
{
    uint32_t slot0_addr;
    uint32_t slot1_addr;
    uint32_t page_size;
} BmsNvramFlashLayout;

const BmsNvramBackend *BmsNvramFlash_GetBackend(void);
const BmsNvramFlashLayout *BmsNvramFlash_GetLayout(void);

#endif
