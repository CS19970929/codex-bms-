#include "bms_algo.h"

void BmsAlgo_RefreshDerivedData(BmsSampleData *sample)
{
    uint8_t i;
    uint32_t pack_mv = 0U;
    uint16_t max_mv = 0U;
    uint16_t min_mv = 0xFFFFU;
    uint8_t max_idx = 0U;
    uint8_t min_idx = 0U;

    if ((sample == 0) || (sample->cell_count == 0U))
    {
        return;
    }

    for (i = 0U; i < sample->cell_count; ++i)
    {
        const uint16_t cell_mv = sample->cell_mv[i];
        pack_mv += cell_mv;

        if (cell_mv >= max_mv)
        {
            max_mv = cell_mv;
            max_idx = i;
        }

        if (cell_mv <= min_mv)
        {
            min_mv = cell_mv;
            min_idx = i;
        }
    }

    sample->pack_mv = pack_mv;
    sample->cell_max_mv = max_mv;
    sample->cell_min_mv = min_mv;
    sample->cell_delta_mv = (uint16_t)(max_mv - min_mv);
    sample->cell_max_index = max_idx;
    sample->cell_min_index = min_idx;
}

void BmsAlgo_UpdateRunState(BmsContext *ctx)
{
    if (ctx == 0)
    {
        return;
    }

    if (ctx->power_state == BMS_POWER_SHIP)
    {
        ctx->run_state = BMS_RUN_SHIP;
    }
    else if (ctx->faults.cell_ov || ctx->faults.cell_uv || ctx->faults.short_circuit ||
             ctx->faults.afe_comm_lost || ctx->faults.sensor_fault)
    {
        ctx->run_state = BMS_RUN_FAULT;
    }
    else if (ctx->sample.current_ma > 300)
    {
        ctx->run_state = BMS_RUN_CHARGE;
    }
    else if (ctx->sample.current_ma < -300)
    {
        ctx->run_state = BMS_RUN_DISCHARGE;
    }
    else
    {
        ctx->run_state = BMS_RUN_STANDBY;
    }
}
