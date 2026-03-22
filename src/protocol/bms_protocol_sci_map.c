#include "bms_protocol_sci_map.h"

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

uint16_t BmsSciMap_RuntimeOffset(uint16_t addr)
{
    return (uint16_t)(addr - BMS_SCI_ADDR_RO_START0);
}

uint16_t BmsSciMap_CellOffset(uint16_t addr)
{
    return (uint16_t)(addr - BMS_SCI_ADDR_RO_START1);
}
