#include "bms_protocol_sci.h"
#include "bms_param_codec.h"
#include "bms_identity.h"
#include "bms_protocol_sci_map.h"
#include "bms_protocol_snapshot.h"

#include <string.h>

/*
 * This file is intentionally minimal.
 * The future implementation must preserve the original Sci_Upper address map.
 * The protocol layer should only map addresses <-> BmsContext/BmsConfig.
 */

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

static bool BmsProtocolSci_ReadIdentityWord(uint16_t addr, const BmsSciReadRequest *req)
{
    BmsIdentity identity;
    uint16_t i;

    BmsIdentity_GetDefault(&identity);

    for (i = 0U; i < req->reg_count; ++i)
    {
        const uint16_t cur_addr = (uint16_t)(addr + i);

        switch (cur_addr)
        {
        case BMS_SCI_ADDR_SN_SERIAL_NUM:
            req->buffer[i] = identity.serial_num_words[0];
            break;
        case BMS_SCI_ADDR_SN_HARDWARE_VER:
            req->buffer[i] = identity.hardware_ver_words[0];
            break;
        case BMS_SCI_ADDR_SN_SOFTWARE_VER:
            req->buffer[i] = identity.software_ver_words[0];
            break;
        default:
            return false;
        }
    }

    return true;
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

    if ((cfg != 0) && BmsSciMap_IsProtectPage(req->start_addr))
    {
        return BmsProtocolSci_ReadProtectPage(cfg, req);
    }

    if ((cfg != 0) && BmsSciMap_IsOtherPage(req->start_addr))
    {
        return BmsProtocolSci_ReadOtherPage(cfg, req);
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
    (void)ctx;

    if ((cfg == 0) || (req == 0) || (req->buffer == 0) || (req->reg_count == 0U))
    {
        return false;
    }

    if (BmsSciMap_IsProtectPage(req->start_addr))
    {
        return BmsParam_DecodeProtect(cfg, BmsSciMap_ProtectOffset(req->start_addr), req->buffer, req->reg_count);
    }

    if (BmsSciMap_IsOtherPage(req->start_addr))
    {
        return BmsParam_DecodeOther(cfg, BmsSciMap_OtherOffset(req->start_addr), req->buffer, req->reg_count);
    }

    return false;
}
