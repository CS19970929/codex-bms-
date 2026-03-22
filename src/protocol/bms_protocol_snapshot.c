#include "bms_protocol_snapshot.h"

#include <string.h>

static uint16_t BmsProtocol_EncodeCurrent100mA(int32_t current_ma)
{
    if (current_ma >= 0)
    {
        return (uint16_t)(current_ma / 100);
    }

    return (uint16_t)(5000 + ((-current_ma) / 100));
}

static uint16_t BmsProtocol_FindTempMax(const BmsContext *ctx)
{
    uint8_t i;
    int16_t temp_max = -32768;

    if ((ctx == 0) || (ctx->sample.temp_count == 0U))
    {
        return 0U;
    }

    for (i = 0U; i < ctx->sample.temp_count; ++i)
    {
        if (ctx->sample.temp_dC[i] > temp_max)
        {
            temp_max = ctx->sample.temp_dC[i];
        }
    }

    if (temp_max < 0)
    {
        return 0U;
    }

    return (uint16_t)temp_max;
}

static uint16_t BmsProtocol_FaultWord0(const BmsFaultBits *faults)
{
    uint16_t word = 0U;

    if (faults == 0)
    {
        return 0U;
    }

    word |= faults->cell_ov ? (1U << 0) : 0U;
    word |= faults->cell_uv ? (1U << 1) : 0U;
    word |= faults->chg_oc ? (1U << 2) : 0U;
    word |= faults->dsg_oc ? (1U << 3) : 0U;
    word |= faults->short_circuit ? (1U << 4) : 0U;
    word |= faults->chg_ot ? (1U << 5) : 0U;
    word |= faults->chg_ut ? (1U << 6) : 0U;
    word |= faults->dsg_ot ? (1U << 7) : 0U;
    word |= faults->dsg_ut ? (1U << 8) : 0U;
    word |= faults->afe_comm_lost ? (1U << 9) : 0U;
    word |= faults->sensor_fault ? (1U << 10) : 0U;

    return word;
}

void BmsProtocol_BuildSnapshot(const BmsContext *ctx, BmsProtocolSnapshot *snapshot)
{
    if ((ctx == 0) || (snapshot == 0))
    {
        return;
    }

    memset(snapshot, 0, sizeof(*snapshot));

    snapshot->pack_voltage_10mv = (uint16_t)((ctx->sample.pack_mv + 5U) / 10U);
    snapshot->current_100ma = BmsProtocol_EncodeCurrent100mA(ctx->sample.current_ma);
    snapshot->temp_max_dC = BmsProtocol_FindTempMax(ctx);
    snapshot->soc_percent = (uint16_t)(ctx->estimator.soc_permille / 10U);
    snapshot->soh_percent = (uint16_t)(ctx->estimator.soh_permille / 10U);
    snapshot->cell_max_mv = ctx->sample.cell_max_mv;
    snapshot->cell_min_mv = ctx->sample.cell_min_mv;
    snapshot->cell_delta_mv = ctx->sample.cell_delta_mv;
    snapshot->balance_mask_lsw = (uint16_t)(ctx->actuator.balance_mask & 0xFFFFU);
    snapshot->fault_word0 = BmsProtocol_FaultWord0(&ctx->faults);
    snapshot->fault_level = (uint16_t)ctx->fault_level;
    snapshot->run_state = (uint16_t)ctx->run_state;
    snapshot->power_state = (uint16_t)ctx->power_state;
    snapshot->cell_count = ctx->sample.cell_count;
    snapshot->temp_count = ctx->sample.temp_count;
}
