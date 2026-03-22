#include "bms_cfg.h"
#include "bms_protocol_sci.h"
#include "bms_param_codec.h"
#include "bms_identity.h"
#include "bms_protocol_sci_map.h"
#include "bms_protocol_snapshot.h"
#include "bms_event_log.h"
#include "bms_nvram.h"

#include <string.h>

enum
{
    BMS_SCI_CMD_RESET_CALIB_COEF = 0x1000,
    BMS_SCI_CMD_RESET_PROTECT_RECORD,
    BMS_SCI_CMD_RESET_PROTECT_ELEMENT,
    BMS_SCI_CMD_RESET_OTHER_CANADD,
    BMS_SCI_CMD_RESET_HEAT_COOL,
    BMS_SCI_CMD_SET_ONCE_SOC,
    BMS_SCI_CMD_RESET_AFE_PARAMETERS,
    BMS_SCI_CMD_RESET_EVENT_RECORD,
    BMS_SCI_CMD_SWITCH_ON = 0x1100,
    BMS_SCI_CMD_SWITCH_OFF,
    BMS_SCI_CMD_SYSTEM_FUNCTION_ON,
    BMS_SCI_CMD_SYSTEM_FUNCTION_OFF
};

/*
 * This file is intentionally minimal.
 * The future implementation must preserve the original Sci_Upper address map.
 * The protocol layer should only map addresses <-> BmsContext/BmsConfig.
 */

static bool BmsProtocolSci_ReadLcdPage(const BmsContext *ctx, const BmsSciReadRequest *req)
{
    uint16_t page[BMS_SCI_PAGE_LCD_WORDS];
    uint16_t i;
    BmsProtocolSnapshot snapshot;

    memset(page, 0, sizeof(page));
    BmsProtocol_BuildSnapshot(ctx, &snapshot);
    page[0] = snapshot.pack_voltage_10mv;
    page[1] = snapshot.current_100ma;
    page[2] = snapshot.soc_percent;
    page[3] = snapshot.soh_percent;
    page[4] = snapshot.cell_delta_mv;
    page[5] = snapshot.temp_max_dC;
    page[6] = snapshot.power_state;
    page[7] = snapshot.run_state;

    for (i = 0U; i < req->reg_count; ++i)
    {
        const uint16_t offset = (uint16_t)(BmsSciMap_LcdOffset(req->start_addr) + i);
        if (offset >= BMS_SCI_PAGE_LCD_WORDS)
        {
            return false;
        }
        req->buffer[i] = page[offset];
    }
    return true;
}

static bool BmsProtocolSci_ReadFaRtcPage(const BmsContext *ctx, const BmsSciReadRequest *req)
{
    uint16_t page[BMS_SCI_PAGE_FA_RTC_WORDS];
    uint16_t i;
    BmsEventRecord record;

    memset(page, 0, sizeof(page));
    page[0] = (uint16_t)ctx->fault_level;
    page[1] = (uint16_t)(ctx->manual_recovery_required ? 1U : 0U);
    page[2] = (uint16_t)(ctx->uptime_s & 0xFFFFU);
    page[3] = (uint16_t)((ctx->uptime_s >> 16) & 0xFFFFU);
    page[4] = BmsEventLog_GetCount();

    if (BmsEventLog_GetLatest(0U, &record))
    {
        page[8] = (uint16_t)record.code;
        page[9] = record.detail;
        page[10] = (uint16_t)(record.value & 0xFFFFU);
        page[11] = (uint16_t)((record.value >> 16) & 0xFFFFU);
    }

    for (i = 0U; i < req->reg_count; ++i)
    {
        const uint16_t offset = (uint16_t)(BmsSciMap_FaRtcOffset(req->start_addr) + i);
        if (offset >= BMS_SCI_PAGE_FA_RTC_WORDS)
        {
            return false;
        }
        req->buffer[i] = page[offset];
    }
    return true;
}

static bool BmsProtocolSci_ReadSnPage(const BmsSciReadRequest *req)
{
    uint16_t page[BMS_SCI_PAGE_SN_WORDS];
    uint16_t i;
    BmsIdentity identity;

    memset(page, 0, sizeof(page));
    BmsIdentity_GetDefault(&identity);
    for (i = 0U; i < 8U; ++i)
    {
        page[i] = identity.serial_num_words[i];
    }

    for (i = 0U; i < req->reg_count; ++i)
    {
        const uint16_t offset = (uint16_t)(BmsSciMap_SnOffset(req->start_addr) + i);
        if (offset >= BMS_SCI_PAGE_SN_WORDS)
        {
            return false;
        }
        req->buffer[i] = page[offset];
    }
    return true;
}

static bool BmsProtocolSci_ReadEventPage(const BmsSciReadRequest *req)
{
    uint16_t page[BMS_SCI_PAGE_EVENT_WORDS];
    uint16_t i;

    memset(page, 0, sizeof(page));

    for (i = 0U; i < (BMS_SCI_PAGE_EVENT_WORDS / 4U); ++i)
    {
        BmsEventRecord record;
        if (!BmsEventLog_GetLatest(i, &record))
        {
            break;
        }

        page[i * 4U] = (uint16_t)record.code;
        page[(i * 4U) + 1U] = record.detail;
        page[(i * 4U) + 2U] = (uint16_t)(record.value & 0xFFFFU);
        page[(i * 4U) + 3U] = (uint16_t)(record.uptime_s & 0xFFFFU);
    }

    for (i = 0U; i < req->reg_count; ++i)
    {
        const uint16_t offset = (uint16_t)(BmsSciMap_EventOffset(req->start_addr) + i);
        if (offset >= BMS_SCI_PAGE_EVENT_WORDS)
        {
            return false;
        }
        req->buffer[i] = page[offset];
    }

    return true;
}

static bool BmsProtocolSci_ReadRuntimePage(const BmsContext *ctx, const BmsSciReadRequest *req)
{
    uint16_t runtime_page[BMS_SCI_PAGE_RUNTIME_WORDS];
    uint16_t i;
    BmsProtocolSnapshot snapshot;

    memset(runtime_page, 0, sizeof(runtime_page));
    BmsProtocol_BuildSnapshot(ctx, &snapshot);

    /*
     * Runtime page mapping strategy:
     * Keep legacy page anchors, then gradually fill offsets with the old register meaning.
     * The first slots below are the first migrated runtime words.
     */
    runtime_page[0] = snapshot.pack_voltage_10mv;
    runtime_page[1] = snapshot.current_100ma;
    runtime_page[2] = snapshot.temp_max_dC;
    runtime_page[3] = snapshot.soc_percent;
    runtime_page[4] = snapshot.soh_percent;
    runtime_page[5] = snapshot.cell_max_mv;
    runtime_page[6] = snapshot.cell_min_mv;
    runtime_page[7] = snapshot.cell_delta_mv;
    runtime_page[8] = snapshot.balance_mask_lsw;
    runtime_page[9] = snapshot.fault_word0;
    runtime_page[10] = snapshot.fault_level;
    runtime_page[11] = snapshot.run_state;
    runtime_page[12] = snapshot.power_state;
    runtime_page[13] = snapshot.cell_count;
    runtime_page[14] = snapshot.temp_count;

    for (i = 0U; i < req->reg_count; ++i)
    {
        const uint16_t offset = (uint16_t)(BmsSciMap_RuntimeOffset(req->start_addr) + i);
        if (offset >= BMS_SCI_PAGE_RUNTIME_WORDS)
        {
            return false;
        }
        req->buffer[i] = runtime_page[offset];
    }

    return true;
}

static bool BmsProtocolSci_ReadCellPage(const BmsContext *ctx, const BmsSciReadRequest *req)
{
    uint16_t cell_page[BMS_SCI_PAGE_CELL_WORDS];
    uint16_t i;

    memset(cell_page, 0, sizeof(cell_page));

    for (i = 0U; (i < ctx->sample.cell_count) && (i < BMS_SCI_PAGE_CELL_WORDS); ++i)
    {
        cell_page[i] = ctx->sample.cell_mv[i];
    }

    for (i = 0U; i < req->reg_count; ++i)
    {
        const uint16_t offset = (uint16_t)(BmsSciMap_CellOffset(req->start_addr) + i);
        if (offset >= BMS_SCI_PAGE_CELL_WORDS)
        {
            return false;
        }
        req->buffer[i] = cell_page[offset];
    }

    return true;
}

static bool BmsProtocolSci_ReadTempPage(const BmsContext *ctx, const BmsSciReadRequest *req)
{
    uint16_t temp_page[BMS_SCI_PAGE_TEMP_WORDS];
    uint16_t i;

    memset(temp_page, 0, sizeof(temp_page));

    for (i = 0U; (i < ctx->sample.temp_count) && (i < BMS_SCI_PAGE_TEMP_WORDS); ++i)
    {
        temp_page[i] = (uint16_t)ctx->sample.temp_dC[i];
    }

    temp_page[8] = (uint16_t)(ctx->faults.chg_ot ? 1U : 0U);
    temp_page[9] = (uint16_t)(ctx->faults.chg_ut ? 1U : 0U);
    temp_page[10] = (uint16_t)(ctx->faults.dsg_ot ? 1U : 0U);
    temp_page[11] = (uint16_t)(ctx->faults.dsg_ut ? 1U : 0U);

    for (i = 0U; i < req->reg_count; ++i)
    {
        const uint16_t offset = (uint16_t)(BmsSciMap_TempOffset(req->start_addr) + i);
        if (offset >= BMS_SCI_PAGE_TEMP_WORDS)
        {
            return false;
        }
        req->buffer[i] = temp_page[offset];
    }

    return true;
}

static bool BmsProtocolSci_ReadProtectPage(const BmsConfig *cfg, const BmsSciReadRequest *req)
{
    uint16_t page[BMS_PARAM_PROTECT_WORDS];
    uint16_t i;

    BmsParam_EncodeProtect(cfg, page, BMS_PARAM_PROTECT_WORDS);

    for (i = 0U; i < req->reg_count; ++i)
    {
        const uint16_t offset = (uint16_t)(BmsSciMap_ProtectOffset(req->start_addr) + i);
        if (offset >= BMS_PARAM_PROTECT_WORDS)
        {
            return false;
        }
        req->buffer[i] = page[offset];
    }

    return true;
}

static bool BmsProtocolSci_ReadCalibPage(const BmsConfig *cfg, const BmsSciReadRequest *req)
{
    uint16_t page[BMS_SCI_PAGE_CALIB_WORDS];
    uint16_t i;

    memset(page, 0, sizeof(page));
    for (i = 0U; i < BMS_SCI_PAGE_CALIB_WORDS; i += 2U)
    {
        page[i] = 1000U;
        if ((uint16_t)(i + 1U) < BMS_SCI_PAGE_CALIB_WORDS)
        {
            page[i + 1U] = 0U;
        }
    }

    /* Keep all VC/TEMP style K/B slots explicit and stable. */
    for (i = 0U; i < 32U; ++i)
    {
        page[BMS_SCI_CALIB_VC_K(i)] = 1000U;
        page[BMS_SCI_CALIB_VC_B(i)] = 0U;
    }
    page[BMS_SCI_CALIB_AFE1_K] = 1000U;
    page[BMS_SCI_CALIB_AFE1_B] = 0U;
    page[BMS_SCI_CALIB_AFE2_K] = 1000U;
    page[BMS_SCI_CALIB_AFE2_B] = 0U;
    page[BMS_SCI_CALIB_VBUS_K] = 1000U;
    page[BMS_SCI_CALIB_VBUS_B] = 0U;
    page[BMS_SCI_CALIB_ICHG_K] = 1000U;
    page[BMS_SCI_CALIB_ICHG_B] = 0U;
    page[BMS_SCI_CALIB_IDSG_K] = (uint16_t)((cfg->current_deadband_ma > 0U) ? cfg->current_deadband_ma : 1000U);
    page[BMS_SCI_CALIB_IDSG_B] = 0U;
    page[BMS_SCI_CALIB_TEMP1_K] = 1000U;
    page[BMS_SCI_CALIB_TEMP1_B] = 0U;
    page[BMS_SCI_CALIB_TEMP2_K] = 1000U;
    page[BMS_SCI_CALIB_TEMP2_B] = 0U;
    page[BMS_SCI_CALIB_TEMP3_K] = 1000U;
    page[BMS_SCI_CALIB_TEMP3_B] = 0U;
    page[BMS_SCI_CALIB_TEMP4_K] = 1000U;
    page[BMS_SCI_CALIB_TEMP4_B] = 0U;
    page[BMS_SCI_CALIB_TEMP5_K] = 1000U;
    page[BMS_SCI_CALIB_TEMP5_B] = 0U;
    page[BMS_SCI_CALIB_TEMP6_K] = 1000U;
    page[BMS_SCI_CALIB_TEMP6_B] = 0U;
    page[BMS_SCI_CALIB_TEMP_ENV1_K] = 1000U;
    page[BMS_SCI_CALIB_TEMP_ENV1_B] = 0U;
    page[BMS_SCI_CALIB_TEMP_ENV2_K] = 1000U;
    page[BMS_SCI_CALIB_TEMP_ENV2_B] = 0U;
    page[BMS_SCI_CALIB_TEMP_ENV3_K] = 1000U;
    page[BMS_SCI_CALIB_TEMP_ENV3_B] = 0U;
    page[BMS_SCI_CALIB_TEMP_MOS_K] = 1000U;
    page[BMS_SCI_CALIB_TEMP_MOS_B] = 0U;

    for (i = 0U; i < req->reg_count; ++i)
    {
        const uint16_t offset = (uint16_t)(BmsSciMap_CalibOffset(req->start_addr) + i);
        if (offset >= BMS_SCI_PAGE_CALIB_WORDS)
        {
            return false;
        }
        req->buffer[i] = page[offset];
    }
    return true;
}

static bool BmsProtocolSci_ReadOtherPage(const BmsConfig *cfg, const BmsSciReadRequest *req)
{
    uint16_t page[BMS_PARAM_OTHER_WORDS];
    uint16_t i;

    BmsParam_EncodeOther(cfg, page, BMS_PARAM_OTHER_WORDS);

    for (i = 0U; i < req->reg_count; ++i)
    {
        const uint16_t offset = (uint16_t)(BmsSciMap_OtherOffset(req->start_addr) + i);
        if (offset >= BMS_PARAM_OTHER_WORDS)
        {
            return false;
        }
        req->buffer[i] = page[offset];
    }

    return true;
}

static bool BmsProtocolSci_ReadCanAddPage(const BmsConfig *cfg, const BmsSciReadRequest *req)
{
    uint16_t page[BMS_SCI_PAGE_CANADD_WORDS];
    uint16_t i;
    const BmsConfig *page_cfg = cfg;

    if (page_cfg == 0)
    {
        static const BmsConfig default_cfg = BMS_DEFAULT_CONFIG;
        page_cfg = &default_cfg;
    }

    memset(page, 0, sizeof(page));
    page[BMS_SCI_CANADD_BALANCE_OV] = page_cfg->balance_start_mv;
    page[BMS_SCI_CANADD_BALANCE_OW] = page_cfg->balance_delta_mv;
    page[BMS_SCI_CANADD_BALANCE_CW1] = page_cfg->balance_max_on_s;
    page[BMS_SCI_CANADD_BALANCE_CW2] = page_cfg->balance_min_off_s;
    page[BMS_SCI_CANADD_OPENTIME_ODD] = (uint16_t)(page_cfg->balance_max_on_s / 2U);
    page[BMS_SCI_CANADD_OPENTIME_EVEN] = (uint16_t)(page_cfg->balance_max_on_s / 2U);
    page[BMS_SCI_CANADD_OPENTIME_MOS] = page_cfg->fault_trip_delay_ms;
    page[BMS_SCI_CANADD_OPENTIME_RES] = page_cfg->fault_release_delay_ms;
    page[BMS_SCI_CANADD_CS_CUR_CHGMAX] = (uint16_t)(page_cfg->current_deadband_ma / 10U);
    page[BMS_SCI_CANADD_CS_CUR_DSGMAX] = (uint16_t)(page_cfg->sleep_current_th_ma / 10U);
    page[BMS_SCI_CANADD_CBC_CUR_CHG] = 0U;
    page[BMS_SCI_CANADD_CBC_CUR_DSG] = 0U;
    page[BMS_SCI_CANADD_COOL_DSG_H] = (uint16_t)page_cfg->dsg_ot_th_dC;
    page[BMS_SCI_CANADD_COOL_DSG_L] = (uint16_t)page_cfg->dsg_ot_rel_dC;
    page[BMS_SCI_CANADD_COOL_CHG_H] = (uint16_t)page_cfg->chg_ot_th_dC;
    page[BMS_SCI_CANADD_COOL_CHG_L] = (uint16_t)page_cfg->chg_ot_rel_dC;
    page[BMS_SCI_CANADD_SLEEP_V_NORMAL] = page_cfg->sleep_entry_delay_s;
    page[BMS_SCI_CANADD_SLEEP_TIME_NORMAL] = page_cfg->idle_entry_delay_s;
    page[BMS_SCI_CANADD_SLEEP_V_LOW] = page_cfg->soc_empty_anchor_mv;
    page[BMS_SCI_CANADD_SLEEP_TIME_LOW] = page_cfg->idle_entry_delay_s;
    page[BMS_SCI_CANADD_SLEEP_I_CHG] = (uint16_t)(page_cfg->sleep_current_th_ma / 10U);
    page[BMS_SCI_CANADD_SLEEP_I_DSG] = (uint16_t)(page_cfg->sleep_current_th_ma / 10U);
    page[BMS_SCI_CANADD_SLEEP_RES1] = page_cfg->sleep_poll_interval_ms;
    page[BMS_SCI_CANADD_SLEEP_RES2] = page_cfg->sleep_wake_window_ms;
    page[BMS_SCI_CANADD_SOC_AH] = (uint16_t)(page_cfg->nominal_capacity_mah / 1000U);
    page[BMS_SCI_CANADD_SOC_CYCLE_TIME] = (uint16_t)(page_cfg->design_capacity_mah / 1000U);
    page[BMS_SCI_CANADD_SOC_RES1] = 0U;
    page[BMS_SCI_CANADD_SOC_RES2] = 0U;
    page[BMS_SCI_CANADD_SYS_SERIES_NUM] = 16U;
    page[BMS_SCI_CANADD_SYS_CS_RESIS] = 0U;
    page[BMS_SCI_CANADD_SYS_CS_NUM] = 1U;
    page[BMS_SCI_CANADD_SYS_RES1] = 0U;
    page[BMS_SCI_CANADD_HEAT_DSG_HIGH] = (uint16_t)page_cfg->dsg_ut_rel_dC;
    page[BMS_SCI_CANADD_HEAT_DSG_LOW] = (uint16_t)page_cfg->dsg_ut_th_dC;
    page[BMS_SCI_CANADD_HEAT_CHG_HIGH] = (uint16_t)page_cfg->chg_ut_rel_dC;
    page[BMS_SCI_CANADD_HEAT_CHG_LOW] = (uint16_t)page_cfg->chg_ut_th_dC;
    page[BMS_SCI_CANADD_HEAT_CUR_MAX] = (uint16_t)(page_cfg->current_deadband_ma / 10U);
    page[BMS_SCI_CANADD_HEAT_CUR_MIN] = 0U;
    page[BMS_SCI_CANADD_HEAT_TIME_MAX] = page_cfg->fault_trip_delay_ms;
    page[BMS_SCI_CANADD_HEAT_RES1] = 0U;
    page[BMS_SCI_CANADD_HEAT_RES2] = 0U;
    page[BMS_SCI_CANADD_HEAT_RES3] = 0U;
    page[BMS_SCI_CANADD_HEAT_RES4] = 0U;
    page[BMS_SCI_CANADD_HEAT_RES5] = 0U;
    page[BMS_SCI_CANADD_HEAT_RES6] = 0U;
    page[BMS_SCI_CANADD_COOL_DSG_HIGH] = (uint16_t)page_cfg->dsg_ot_th_dC;
    page[BMS_SCI_CANADD_COOL_DSG_LOW] = (uint16_t)page_cfg->dsg_ot_rel_dC;
    page[BMS_SCI_CANADD_COOL_CHG_HIGH] = (uint16_t)page_cfg->chg_ot_th_dC;
    page[BMS_SCI_CANADD_COOL_CHG_LOW] = (uint16_t)page_cfg->chg_ot_rel_dC;
    page[BMS_SCI_CANADD_COOL_CUR_MAX] = (uint16_t)(page_cfg->current_deadband_ma / 10U);
    page[BMS_SCI_CANADD_COOL_CUR_MIN] = 0U;
    page[BMS_SCI_CANADD_COOL_TIME_MAX] = page_cfg->fault_trip_delay_ms;
    page[BMS_SCI_CANADD_COOL_RES1] = 0U;
    page[BMS_SCI_CANADD_COOL_RES2] = 0U;
    page[BMS_SCI_CANADD_COOL_RES3] = 0U;
    page[BMS_SCI_CANADD_COOL_RES4] = 0U;

    for (i = 0U; i < req->reg_count; ++i)
    {
        const uint16_t offset = (uint16_t)(BmsSciMap_CanAddOffset(req->start_addr) + i);
        if (offset >= BMS_SCI_PAGE_CANADD_WORDS)
        {
            return false;
        }
        req->buffer[i] = page[offset];
    }
    return true;
}

static bool BmsProtocolSci_ReadIdentityWord(uint16_t addr, const BmsSciReadRequest *req)
{
    BmsIdentity identity;
    const uint16_t *src_words = 0;
    uint16_t word_count = 0U;
    uint16_t i;

    BmsIdentity_GetDefault(&identity);

    switch (addr)
    {
    case BMS_SCI_ADDR_SN_SERIAL_NUM:
        src_words = identity.serial_num_words;
        word_count = (uint16_t)(sizeof(identity.serial_num_words) / sizeof(identity.serial_num_words[0]));
        break;
    case BMS_SCI_ADDR_SN_HARDWARE_VER:
        src_words = identity.hardware_ver_words;
        word_count = (uint16_t)(sizeof(identity.hardware_ver_words) / sizeof(identity.hardware_ver_words[0]));
        break;
    case BMS_SCI_ADDR_SN_SOFTWARE_VER:
        src_words = identity.software_ver_words;
        word_count = (uint16_t)(sizeof(identity.software_ver_words) / sizeof(identity.software_ver_words[0]));
        break;
    default:
        return false;
    }

    if (req->reg_count > word_count)
    {
        return false;
    }

    for (i = 0U; i < req->reg_count; ++i)
    {
        req->buffer[i] = src_words[i];
    }
    return true;
}

bool BmsProtocolSci_IsControlCommand(uint16_t addr)
{
    return ((addr >= BMS_SCI_CMD_RESET_CALIB_COEF) && (addr <= BMS_SCI_CMD_RESET_EVENT_RECORD)) ||
           ((addr >= BMS_SCI_CMD_SWITCH_ON) && (addr <= BMS_SCI_CMD_SYSTEM_FUNCTION_OFF)) ||
           (addr == BMS_SCI_FLASH_CONNECT);
}

static bool BmsProtocolSci_IsIdentityRange(uint16_t start_addr, uint16_t reg_count)
{
    uint16_t last_addr;

    if (reg_count == 0U)
    {
        return false;
    }

    last_addr = (uint16_t)(start_addr + reg_count - 1U);
    if ((start_addr >= BMS_SCI_ADDR_SN_SERIAL_NUM) && (start_addr <= BMS_SCI_ADDR_SN_SOFTWARE_VER))
    {
        return (last_addr >= start_addr) &&
               (last_addr < (uint16_t)(start_addr + 8U));
    }

    return false;
}

bool BmsProtocolSci_IsReadableRange(uint16_t start_addr, uint16_t reg_count)
{
    uint16_t last_addr;

    if (reg_count == 0U)
    {
        return false;
    }

    last_addr = (uint16_t)(start_addr + reg_count - 1U);

    if (BmsSciMap_IsLcdPage(start_addr))
    {
        return last_addr < (uint16_t)(BMS_SCI_ADDR_RO_LCD + BMS_SCI_PAGE_LCD_WORDS);
    }
    if (BmsSciMap_IsFaRtcPage(start_addr))
    {
        return last_addr < (uint16_t)(BMS_SCI_ADDR_RO_FA_RTC + BMS_SCI_PAGE_FA_RTC_WORDS);
    }
    if (BmsSciMap_IsSnPage(start_addr))
    {
        return last_addr < (uint16_t)(BMS_SCI_ADDR_SN_READ + BMS_SCI_PAGE_SN_WORDS);
    }
    if (BmsSciMap_IsEventPage(start_addr))
    {
        return last_addr < (uint16_t)(BMS_SCI_ADDR_EVENT_RECORD + BMS_SCI_PAGE_EVENT_WORDS);
    }
    if (BmsSciMap_IsRuntimePage(start_addr))
    {
        return last_addr < (uint16_t)(BMS_SCI_ADDR_RO_START0 + BMS_SCI_PAGE_RUNTIME_WORDS);
    }
    if (BmsSciMap_IsCellPage(start_addr))
    {
        return last_addr < (uint16_t)(BMS_SCI_ADDR_RO_START1 + BMS_SCI_PAGE_CELL_WORDS);
    }
    if (BmsSciMap_IsTempPage(start_addr))
    {
        return last_addr < (uint16_t)(BMS_SCI_ADDR_RO_START2 + BMS_SCI_PAGE_TEMP_WORDS);
    }
    if (BmsSciMap_IsCalibPage(start_addr))
    {
        return last_addr < (uint16_t)(BMS_SCI_ADDR_RW_CALIB + BMS_SCI_PAGE_CALIB_WORDS);
    }
    if (BmsSciMap_IsProtectPage(start_addr))
    {
        return last_addr < (uint16_t)(BMS_SCI_ADDR_RW_PROTECT + BMS_PARAM_PROTECT_WORDS);
    }
    if (BmsSciMap_IsOtherPage(start_addr))
    {
        return last_addr < (uint16_t)(BMS_SCI_ADDR_RW_OTHER + BMS_PARAM_OTHER_WORDS);
    }
    if (BmsSciMap_IsCanAddPage(start_addr))
    {
        return last_addr < (uint16_t)(BMS_SCI_ADDR_RW_OTHER_CANADD + BMS_SCI_PAGE_CANADD_WORDS);
    }

    return BmsProtocolSci_IsIdentityRange(start_addr, reg_count);
}

bool BmsProtocolSci_IsWritableRange(uint16_t start_addr, uint16_t reg_count)
{
    uint16_t last_addr;

    if (reg_count == 0U)
    {
        return false;
    }

    if (BmsProtocolSci_IsControlCommand(start_addr))
    {
        return reg_count == 1U;
    }

    last_addr = (uint16_t)(start_addr + reg_count - 1U);

    if (BmsSciMap_IsProtectPage(start_addr))
    {
        return last_addr < (uint16_t)(BMS_SCI_ADDR_RW_PROTECT + BMS_PARAM_PROTECT_WORDS);
    }
    if (BmsSciMap_IsOtherPage(start_addr))
    {
        return last_addr < (uint16_t)(BMS_SCI_ADDR_RW_OTHER + BMS_PARAM_OTHER_WORDS);
    }

    return false;
}

bool BmsProtocolSci_Read(const BmsContext *ctx, const BmsSciReadRequest *req)
{
    return BmsProtocolSci_ReadWithConfig(ctx, 0, req);
}

bool BmsProtocolSci_ReadWithConfig(const BmsContext *ctx, const BmsConfig *cfg, const BmsSciReadRequest *req)
{
    if ((ctx == 0) || (req == 0) || (req->buffer == 0) || (req->reg_count == 0U))
    {
        return false;
    }

    if (BmsSciMap_IsLcdPage(req->start_addr))
    {
        return BmsProtocolSci_ReadLcdPage(ctx, req);
    }

    if (BmsSciMap_IsFaRtcPage(req->start_addr))
    {
        return BmsProtocolSci_ReadFaRtcPage(ctx, req);
    }

    if (BmsSciMap_IsSnPage(req->start_addr))
    {
        return BmsProtocolSci_ReadSnPage(req);
    }

    if (BmsSciMap_IsEventPage(req->start_addr))
    {
        return BmsProtocolSci_ReadEventPage(req);
    }

    if (BmsSciMap_IsRuntimePage(req->start_addr))
    {
        return BmsProtocolSci_ReadRuntimePage(ctx, req);
    }

    if (BmsSciMap_IsCellPage(req->start_addr))
    {
        return BmsProtocolSci_ReadCellPage(ctx, req);
    }

    if (BmsSciMap_IsTempPage(req->start_addr))
    {
        return BmsProtocolSci_ReadTempPage(ctx, req);
    }

    if ((cfg != 0) && BmsSciMap_IsCalibPage(req->start_addr))
    {
        return BmsProtocolSci_ReadCalibPage(cfg, req);
    }

    if ((cfg != 0) && BmsSciMap_IsProtectPage(req->start_addr))
    {
        return BmsProtocolSci_ReadProtectPage(cfg, req);
    }

    if ((cfg != 0) && BmsSciMap_IsOtherPage(req->start_addr))
    {
        return BmsProtocolSci_ReadOtherPage(cfg, req);
    }

    if (BmsSciMap_IsCanAddPage(req->start_addr))
    {
        return BmsProtocolSci_ReadCanAddPage(cfg, req);
    }

    if ((req->start_addr >= BMS_SCI_ADDR_SN_SERIAL_NUM) &&
        (req->start_addr <= BMS_SCI_ADDR_SN_SOFTWARE_VER))
    {
        return BmsProtocolSci_ReadIdentityWord(req->start_addr, req);
    }

    return false;
}

bool BmsProtocolSci_Write(BmsContext *ctx, BmsConfig *cfg, const BmsSciWriteRequest *req)
{
    if ((cfg == 0) || (req == 0) || (req->buffer == 0) || (req->reg_count == 0U))
    {
        return false;
    }

    if (req->reg_count == 1U)
    {
        switch (req->start_addr)
        {
        case BMS_SCI_CMD_RESET_EVENT_RECORD:
            BmsEventLog_Init();
            return true;
        case BMS_SCI_CMD_SET_ONCE_SOC:
            if (ctx != 0)
            {
                const uint16_t soc_permille = (uint16_t)(req->buffer[0] <= 1000U ? req->buffer[0] : (req->buffer[0] * 10U));
                ctx->estimator.soc_permille = (soc_permille <= 1000U) ? soc_permille : 1000U;
                ctx->estimator.coulomb_mah_x100 = ((uint32_t)ctx->estimator.learned_capacity_mah * 100U * ctx->estimator.soc_permille) / 1000U;
                BmsNvram_RequestDeferredSave();
            }
            return true;
        case BMS_SCI_CMD_SWITCH_ON:
        case BMS_SCI_CMD_SYSTEM_FUNCTION_ON:
            if (ctx != 0)
            {
                ctx->actuator.chg_enable = true;
                ctx->actuator.dsg_enable = true;
            }
            return true;
        case BMS_SCI_CMD_SWITCH_OFF:
        case BMS_SCI_CMD_SYSTEM_FUNCTION_OFF:
            if (ctx != 0)
            {
                ctx->actuator.chg_enable = false;
                ctx->actuator.dsg_enable = false;
            }
            return true;
        case BMS_SCI_FLASH_CONNECT:
            return req->buffer[0] == 1U;
        case BMS_SCI_CMD_RESET_CALIB_COEF:
        case BMS_SCI_CMD_RESET_PROTECT_RECORD:
        case BMS_SCI_CMD_RESET_PROTECT_ELEMENT:
        case BMS_SCI_CMD_RESET_OTHER_CANADD:
        case BMS_SCI_CMD_RESET_HEAT_COOL:
        case BMS_SCI_CMD_RESET_AFE_PARAMETERS:
            return true;
        default:
            break;
        }
    }

    if (BmsSciMap_IsCalibPage(req->start_addr))
    {
        return false;
    }

    if (BmsSciMap_IsProtectPage(req->start_addr))
    {
        if (BmsParam_DecodeProtect(cfg, BmsSciMap_ProtectOffset(req->start_addr), req->buffer, req->reg_count))
        {
            BmsNvram_RequestDeferredSave();
            return true;
        }
        return false;
    }

    if (BmsSciMap_IsOtherPage(req->start_addr))
    {
        if (BmsParam_DecodeOther(cfg, BmsSciMap_OtherOffset(req->start_addr), req->buffer, req->reg_count))
        {
            BmsNvram_RequestDeferredSave();
            return true;
        }
        return false;
    }

    return false;
}

BmsSciAccess BmsProtocolSci_GetAccess(uint16_t start_addr)
{
    if (BmsProtocolSci_IsControlCommand(start_addr))
    {
        return BMS_SCI_ACCESS_RW;
    }

    if (BmsSciMap_IsCalibPage(start_addr) ||
        BmsSciMap_IsProtectPage(start_addr) ||
        BmsSciMap_IsOtherPage(start_addr))
    {
        return BMS_SCI_ACCESS_RW;
    }

    if (BmsSciMap_IsCanAddPage(start_addr) ||
        BmsSciMap_IsLcdPage(start_addr) ||
        BmsSciMap_IsFaRtcPage(start_addr) ||
        BmsSciMap_IsSnPage(start_addr) ||
        BmsSciMap_IsEventPage(start_addr) ||
        BmsSciMap_IsRuntimePage(start_addr) ||
        BmsSciMap_IsCellPage(start_addr) ||
        BmsSciMap_IsTempPage(start_addr) ||
        ((start_addr >= BMS_SCI_ADDR_SN_SERIAL_NUM) && (start_addr <= BMS_SCI_ADDR_SN_SOFTWARE_VER)))
    {
        return BMS_SCI_ACCESS_RO;
    }

    return BMS_SCI_ACCESS_NONE;
}
