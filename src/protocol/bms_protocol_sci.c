#include "bms_protocol_sci.h"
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

bool BmsProtocolSci_Read(const BmsContext *ctx, const BmsSciReadRequest *req)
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

    return false;
}

bool BmsProtocolSci_Write(BmsContext *ctx, BmsConfig *cfg, const BmsSciWriteRequest *req)
{
    (void)ctx;
    (void)cfg;
    (void)req;
    return false;
}
