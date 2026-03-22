#include "bms_policy_balance.h"

#define BMS_BALANCE_MAX_SIMULTANEOUS_CELLS 2U

static uint16_t BmsPolicy_AbsCurrent(int32_t current_ma)
{
    return (current_ma >= 0) ? (uint16_t)current_ma : (uint16_t)(-current_ma);
}

static int16_t BmsPolicyBalance_MaxTemp(const BmsSampleData *sample)
{
    uint8_t i;
    int16_t max_temp = -32768;

    if ((sample == 0) || (sample->temp_count == 0U))
    {
        return 0;
    }

    for (i = 0U; i < sample->temp_count; ++i)
    {
        if (sample->temp_dC[i] > max_temp)
        {
            max_temp = sample->temp_dC[i];
        }
    }

    return max_temp;
}

static bool BmsPolicyBalance_Inhibit(const BmsContext *ctx, const BmsConfig *cfg)
{
    const int16_t max_temp = BmsPolicyBalance_MaxTemp(&ctx->sample);

    if ((ctx == 0) || (cfg == 0) || (!ctx->sample.valid) || (ctx->sample.cell_count == 0U))
    {
        return true;
    }

    if (!ctx->balance_allowed || (ctx->power_state != BMS_POWER_ACTIVE))
    {
        return true;
    }

    if (ctx->faults.afe_comm_lost || ctx->faults.sensor_fault || ctx->faults.cell_ov ||
        ctx->faults.cell_uv || ctx->faults.short_circuit)
    {
        return true;
    }

    if (ctx->sample.cell_min_mv < cfg->balance_start_mv)
    {
        return true;
    }

    if (ctx->sample.cell_delta_mv < cfg->balance_delta_mv)
    {
        return true;
    }

    if ((ctx->sample.temp_count > 0U) &&
        ((max_temp >= (cfg->dsg_ot_rel_dC - 50)) || (max_temp <= (cfg->chg_ut_rel_dC + 50))))
    {
        return true;
    }

    if ((BmsPolicy_AbsCurrent(ctx->sample.current_ma) > cfg->current_deadband_ma) &&
        !ctx->sample.charger_present)
    {
        return true;
    }

    return (ctx->estimator.rest_seconds < cfg->balance_min_rest_s) && !ctx->sample.charger_present;
}

uint32_t BmsPolicyBalance_BuildMask(BmsContext *ctx, const BmsConfig *cfg, uint16_t period_ms)
{
    uint8_t i;
    uint8_t selected = 0U;
    uint32_t mask = 0U;
    uint32_t avg_mv;

    if ((ctx == 0) || (cfg == 0))
    {
        return 0U;
    }

    if (ctx->balance_rt.cooldown_ms > period_ms)
    {
        ctx->balance_rt.cooldown_ms -= period_ms;
    }
    else
    {
        ctx->balance_rt.cooldown_ms = 0U;
    }

    if (BmsPolicyBalance_Inhibit(ctx, cfg) || (ctx->balance_rt.cooldown_ms != 0U))
    {
        ctx->balance_rt.last_mask = 0U;
        ctx->balance_rt.active_ms = 0U;
        return 0U;
    }

    avg_mv = ctx->sample.pack_mv / ctx->sample.cell_count;
    for (i = 0U; (i < ctx->sample.cell_count) && (i < 32U); ++i)
    {
        if (ctx->sample.cell_mv[i] >= (avg_mv + cfg->balance_release_mv))
        {
            if (selected < BMS_BALANCE_MAX_SIMULTANEOUS_CELLS)
            {
                mask |= (1UL << i);
                selected++;
            }
        }
    }

    if (mask == 0U)
    {
        ctx->balance_rt.last_mask = 0U;
        ctx->balance_rt.active_ms = 0U;
        return 0U;
    }

    if (ctx->balance_rt.last_mask == mask)
    {
        ctx->balance_rt.active_ms += period_ms;
    }
    else
    {
        ctx->balance_rt.active_ms = period_ms;
    }

    ctx->balance_rt.last_mask = mask;

    if (ctx->balance_rt.active_ms >= ((uint32_t)cfg->balance_max_on_s * 1000U))
    {
        ctx->balance_rt.cooldown_ms = (uint32_t)cfg->balance_min_off_s * 1000U;
        ctx->balance_rt.active_ms = 0U;
        ctx->balance_rt.last_mask = 0U;
        return 0U;
    }

    return mask;
}
