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
#define BMS_SCI_ADDR_EVENT_RECORD       ((uint16_t)0xC008)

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
#define BMS_SCI_PAGE_LCD_WORDS          16U
#define BMS_SCI_PAGE_FA_RTC_WORDS       16U
#define BMS_SCI_PAGE_SN_WORDS           16U
#define BMS_SCI_PAGE_EVENT_WORDS        32U
#define BMS_SCI_PAGE_CALIB_WORDS        94U
#define BMS_SCI_PAGE_CANADD_WORDS       56U

enum
{
    BMS_SCI_CALIB_VC_BASE = 0U,
    BMS_SCI_CALIB_AFE1_K = 64U,
    BMS_SCI_CALIB_AFE1_B,
    BMS_SCI_CALIB_AFE2_K,
    BMS_SCI_CALIB_AFE2_B,
    BMS_SCI_CALIB_VBUS_K,
    BMS_SCI_CALIB_VBUS_B,
    BMS_SCI_CALIB_ICHG_K,
    BMS_SCI_CALIB_ICHG_B,
    BMS_SCI_CALIB_IDSG_K,
    BMS_SCI_CALIB_IDSG_B,
    BMS_SCI_CALIB_TEMP1_K,
    BMS_SCI_CALIB_TEMP1_B,
    BMS_SCI_CALIB_TEMP2_K,
    BMS_SCI_CALIB_TEMP2_B,
    BMS_SCI_CALIB_TEMP3_K,
    BMS_SCI_CALIB_TEMP3_B,
    BMS_SCI_CALIB_TEMP4_K,
    BMS_SCI_CALIB_TEMP4_B,
    BMS_SCI_CALIB_TEMP5_K,
    BMS_SCI_CALIB_TEMP5_B,
    BMS_SCI_CALIB_TEMP6_K,
    BMS_SCI_CALIB_TEMP6_B,
    BMS_SCI_CALIB_TEMP_ENV1_K,
    BMS_SCI_CALIB_TEMP_ENV1_B,
    BMS_SCI_CALIB_TEMP_ENV2_K,
    BMS_SCI_CALIB_TEMP_ENV2_B,
    BMS_SCI_CALIB_TEMP_ENV3_K,
    BMS_SCI_CALIB_TEMP_ENV3_B,
    BMS_SCI_CALIB_TEMP_MOS_K,
    BMS_SCI_CALIB_TEMP_MOS_B
};

#define BMS_SCI_CALIB_VC_K(index) ((uint16_t)(BMS_SCI_CALIB_VC_BASE + ((index) * 2U)))
#define BMS_SCI_CALIB_VC_B(index) ((uint16_t)(BMS_SCI_CALIB_VC_BASE + ((index) * 2U) + 1U))

enum
{
    BMS_SCI_CANADD_BALANCE_OV = 0U,
    BMS_SCI_CANADD_BALANCE_OW,
    BMS_SCI_CANADD_BALANCE_CW1,
    BMS_SCI_CANADD_BALANCE_CW2,
    BMS_SCI_CANADD_OPENTIME_ODD,
    BMS_SCI_CANADD_OPENTIME_EVEN,
    BMS_SCI_CANADD_OPENTIME_MOS,
    BMS_SCI_CANADD_OPENTIME_RES,
    BMS_SCI_CANADD_CS_CUR_CHGMAX,
    BMS_SCI_CANADD_CS_CUR_DSGMAX,
    BMS_SCI_CANADD_CBC_CUR_CHG,
    BMS_SCI_CANADD_CBC_CUR_DSG,
    BMS_SCI_CANADD_COOL_DSG_H,
    BMS_SCI_CANADD_COOL_DSG_L,
    BMS_SCI_CANADD_COOL_CHG_H,
    BMS_SCI_CANADD_COOL_CHG_L,
    BMS_SCI_CANADD_SLEEP_V_NORMAL,
    BMS_SCI_CANADD_SLEEP_TIME_NORMAL,
    BMS_SCI_CANADD_SLEEP_V_LOW,
    BMS_SCI_CANADD_SLEEP_TIME_LOW,
    BMS_SCI_CANADD_SLEEP_I_CHG,
    BMS_SCI_CANADD_SLEEP_I_DSG,
    BMS_SCI_CANADD_SLEEP_RES1,
    BMS_SCI_CANADD_SLEEP_RES2,
    BMS_SCI_CANADD_SOC_AH,
    BMS_SCI_CANADD_SOC_CYCLE_TIME,
    BMS_SCI_CANADD_SOC_RES1,
    BMS_SCI_CANADD_SOC_RES2,
    BMS_SCI_CANADD_SYS_SERIES_NUM,
    BMS_SCI_CANADD_SYS_CS_RESIS,
    BMS_SCI_CANADD_SYS_CS_NUM,
    BMS_SCI_CANADD_SYS_RES1,
    BMS_SCI_CANADD_HEAT_DSG_HIGH,
    BMS_SCI_CANADD_HEAT_DSG_LOW,
    BMS_SCI_CANADD_HEAT_CHG_HIGH,
    BMS_SCI_CANADD_HEAT_CHG_LOW,
    BMS_SCI_CANADD_HEAT_CUR_MAX,
    BMS_SCI_CANADD_HEAT_CUR_MIN,
    BMS_SCI_CANADD_HEAT_TIME_MAX,
    BMS_SCI_CANADD_HEAT_RES1,
    BMS_SCI_CANADD_HEAT_RES2,
    BMS_SCI_CANADD_HEAT_RES3,
    BMS_SCI_CANADD_HEAT_RES4,
    BMS_SCI_CANADD_HEAT_RES5,
    BMS_SCI_CANADD_HEAT_RES6,
    BMS_SCI_CANADD_COOL_DSG_HIGH,
    BMS_SCI_CANADD_COOL_DSG_LOW,
    BMS_SCI_CANADD_COOL_CHG_HIGH,
    BMS_SCI_CANADD_COOL_CHG_LOW,
    BMS_SCI_CANADD_COOL_CUR_MAX,
    BMS_SCI_CANADD_COOL_CUR_MIN,
    BMS_SCI_CANADD_COOL_TIME_MAX,
    BMS_SCI_CANADD_COOL_RES1,
    BMS_SCI_CANADD_COOL_RES2,
    BMS_SCI_CANADD_COOL_RES3,
    BMS_SCI_CANADD_COOL_RES4
};

bool BmsSciMap_IsCalibPage(uint16_t start_addr);
bool BmsSciMap_IsCanAddPage(uint16_t start_addr);
bool BmsSciMap_IsLcdPage(uint16_t start_addr);
bool BmsSciMap_IsFaRtcPage(uint16_t start_addr);
bool BmsSciMap_IsSnPage(uint16_t start_addr);
bool BmsSciMap_IsEventPage(uint16_t start_addr);
bool BmsSciMap_IsRuntimePage(uint16_t start_addr);
bool BmsSciMap_IsCellPage(uint16_t start_addr);
bool BmsSciMap_IsTempPage(uint16_t start_addr);
bool BmsSciMap_IsProtectPage(uint16_t start_addr);
bool BmsSciMap_IsOtherPage(uint16_t start_addr);
uint16_t BmsSciMap_CalibOffset(uint16_t addr);
uint16_t BmsSciMap_CanAddOffset(uint16_t addr);
uint16_t BmsSciMap_LcdOffset(uint16_t addr);
uint16_t BmsSciMap_FaRtcOffset(uint16_t addr);
uint16_t BmsSciMap_SnOffset(uint16_t addr);
uint16_t BmsSciMap_EventOffset(uint16_t addr);
uint16_t BmsSciMap_RuntimeOffset(uint16_t addr);
uint16_t BmsSciMap_CellOffset(uint16_t addr);
uint16_t BmsSciMap_TempOffset(uint16_t addr);
uint16_t BmsSciMap_ProtectOffset(uint16_t addr);
uint16_t BmsSciMap_OtherOffset(uint16_t addr);

#endif
