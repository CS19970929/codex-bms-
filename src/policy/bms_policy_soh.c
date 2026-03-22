#include "bms_policy_soh.h"

static uint16_t BmsPolicySoh_ClampPermille(uint16_t value)
{
    if (value > 1000U)
    {
        return 1000U;
    }

    return value;
}

void BmsPolicySoh_Update(BmsContext *ctx, const BmsConfig *cfg)
{
    uint32_t learned_capacity_mah;

    if ((ctx == 0) || (cfg == 0) || (cfg->design_capacity_mah == 0U))
    {
        return;
    }

    if (ctx->estimator.learned_capacity_mah == 0U)
    {
        ctx->estimator.learned_capacity_mah = cfg->nominal_capacity_mah;
    }

    if (ctx->estimator.full_anchor_seen && ctx->estimator.empty_anchor_seen &&
        (ctx->estimator.discharge_mah_x100_since_full >= ((uint32_t)cfg->soh_learn_floor_mah * 100U)))
    {
        const uint32_t measured_mah = ctx->estimator.discharge_mah_x100_since_full / 100U;
        learned_capacity_mah = ((ctx->estimator.learned_capacity_mah * 7U) + (measured_mah * 3U)) / 10U;
        if (learned_capacity_mah < cfg->soh_learn_floor_mah)
        {
            learned_capacity_mah = cfg->soh_learn_floor_mah;
        }
        if (learned_capacity_mah > cfg->design_capacity_mah)
        {
            learned_capacity_mah = cfg->design_capacity_mah;
        }
        ctx->estimator.learned_capacity_mah = learned_capacity_mah;
        ctx->estimator.full_anchor_seen = false;
        ctx->estimator.empty_anchor_seen = false;
        ctx->estimator.discharge_mah_x100_since_full = 0U;
    }

    ctx->estimator.cycle_count_x100 = ctx->estimator.throughput_mah / (2U * cfg->design_capacity_mah);
    ctx->estimator.soh_permille = (uint16_t)((ctx->estimator.learned_capacity_mah * 1000U) / cfg->design_capacity_mah);
    ctx->estimator.soh_permille = BmsPolicySoh_ClampPermille(ctx->estimator.soh_permille);
}
