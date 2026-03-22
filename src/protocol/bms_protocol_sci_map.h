#ifndef BMS_PROTOCOL_SCI_MAP_H
#define BMS_PROTOCOL_SCI_MAP_H

#include <stdint.h>
#include <stdbool.h>

/*
 * These page anchors intentionally follow the legacy Sci_Upper address layout.
 * The final migration should preserve these page starts and fill in all offsets.
 */

#define BMS_SCI_ADDR_RW_CALIB           ((uint16_t)0x2000)
#define BMS_SCI_ADDR_RW_PROTECT         ((uint16_t)0x2100)
#define BMS_SCI_ADDR_RW_OTHER           ((uint16_t)0x2200)
#define BMS_SCI_ADDR_RW_OTHER_CANADD    ((uint16_t)0x2300)

#define BMS_SCI_ADDR_RO_LCD             ((uint16_t)0xC000)
#define BMS_SCI_ADDR_RO_FA_RTC          ((uint16_t)0xC001)
#define BMS_SCI_ADDR_SN_READ            ((uint16_t)0xC002)

#define BMS_SCI_ADDR_RO_START0          ((uint16_t)0xD000)
#define BMS_SCI_ADDR_RO_START1          ((uint16_t)0xD100)
#define BMS_SCI_ADDR_RO_START2          ((uint16_t)0xD200)

#define BMS_SCI_ADDR_SN_SERIAL_NUM      ((uint16_t)0xFFF0)
#define BMS_SCI_ADDR_SN_HARDWARE_VER    ((uint16_t)0xFFF1)
#define BMS_SCI_ADDR_SN_SOFTWARE_VER    ((uint16_t)0xFFF2)

#define BMS_SCI_FLASH_CONNECT           ((uint16_t)0xFFFD)

#define BMS_SCI_PAGE_RUNTIME_WORDS      64U
#define BMS_SCI_PAGE_CELL_WORDS         64U
#define BMS_SCI_PAGE_TEMP_WORDS         32U

bool BmsSciMap_IsRuntimePage(uint16_t start_addr);
bool BmsSciMap_IsCellPage(uint16_t start_addr);
bool BmsSciMap_IsTempPage(uint16_t start_addr);
bool BmsSciMap_IsProtectPage(uint16_t start_addr);
bool BmsSciMap_IsOtherPage(uint16_t start_addr);
uint16_t BmsSciMap_RuntimeOffset(uint16_t addr);
uint16_t BmsSciMap_CellOffset(uint16_t addr);
uint16_t BmsSciMap_TempOffset(uint16_t addr);
uint16_t BmsSciMap_ProtectOffset(uint16_t addr);
uint16_t BmsSciMap_OtherOffset(uint16_t addr);

#endif
