#include "bms_protocol_sci_map.h"

#include "bms_param_codec.h"

bool BmsSciMap_IsRuntimePage(uint16_t start_addr)
{
    return (start_addr >= BMS_SCI_ADDR_RO_START0) &&
           (start_addr < (uint16_t)(BMS_SCI_ADDR_RO_START0 + BMS_SCI_PAGE_RUNTIME_WORDS));
}

bool BmsSciMap_IsCellPage(uint16_t start_addr)
{
    return (start_addr >= BMS_SCI_ADDR_RO_START1) &&
           (start_addr < (uint16_t)(BMS_SCI_ADDR_RO_START1 + BMS_SCI_PAGE_CELL_WORDS));
}

bool BmsSciMap_IsTempPage(uint16_t start_addr)
{
    return (start_addr >= BMS_SCI_ADDR_RO_START2) &&
           (start_addr < (uint16_t)(BMS_SCI_ADDR_RO_START2 + BMS_SCI_PAGE_TEMP_WORDS));
}

bool BmsSciMap_IsProtectPage(uint16_t start_addr)
{
    return (start_addr >= BMS_SCI_ADDR_RW_PROTECT) &&
           (start_addr < (uint16_t)(BMS_SCI_ADDR_RW_PROTECT + BMS_PARAM_PROTECT_WORDS));
}

bool BmsSciMap_IsOtherPage(uint16_t start_addr)
{
    return (start_addr >= BMS_SCI_ADDR_RW_OTHER) &&
           (start_addr < (uint16_t)(BMS_SCI_ADDR_RW_OTHER + BMS_PARAM_OTHER_WORDS));
}

uint16_t BmsSciMap_RuntimeOffset(uint16_t addr)
{
    return (uint16_t)(addr - BMS_SCI_ADDR_RO_START0);
}

uint16_t BmsSciMap_CellOffset(uint16_t addr)
{
    return (uint16_t)(addr - BMS_SCI_ADDR_RO_START1);
}

uint16_t BmsSciMap_TempOffset(uint16_t addr)
{
    return (uint16_t)(addr - BMS_SCI_ADDR_RO_START2);
}

uint16_t BmsSciMap_ProtectOffset(uint16_t addr)
{
    return (uint16_t)(addr - BMS_SCI_ADDR_RW_PROTECT);
}

uint16_t BmsSciMap_OtherOffset(uint16_t addr)
{
    return (uint16_t)(addr - BMS_SCI_ADDR_RW_OTHER);
}
