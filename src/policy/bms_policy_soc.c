#include "bms_policy_soc.h"

typedef enum
{
    BMS_SOC_CHEM_LFP = 0,
    BMS_SOC_CHEM_NCM
} BmsSocChemistry;

static uint16_t BmsPolicySoc_ClampPermille(uint16_t value)
{
    if (value > 1000U)
    {
        return 1000U;
    }

    return value;
}

static uint16_t BmsPolicySoc_AbsCurrent(int32_t current_ma)
{
    return (current_ma >= 0) ? (uint16_t)current_ma : (uint16_t)(-current_ma);
}

static BmsSocChemistry BmsPolicySoc_DetectChemistry(const BmsConfig *cfg)
{
    if ((cfg != 0) && (cfg->cell_ov_th_mv >= 4200U))
    {
        return BMS_SOC_CHEM_NCM;
    }

    return BMS_SOC_CHEM_LFP;
}

static uint16_t BmsPolicySoc_FromOcv(BmsSocChemistry chemistry, uint16_t cell_mv)
{
    static const uint16_t mv_table_lfp[] = {2800U, 3000U, 3150U, 3250U, 3320U, 3360U, 3400U, 3450U, 3520U, 3600U, 3650U};
    static const uint16_t mv_table_ncm[] = {3000U, 3300U, 3450U, 3550U, 3650U, 3720U, 3780U, 3870U, 3970U, 4080U, 4180U};
    static const uint16_t soc_table[] = {0U, 80U, 160U, 300U, 450U, 600U, 720U, 820U, 900U, 970U, 1000U};
    const uint16_t *mv_table = (chemistry == BMS_SOC_CHEM_NCM) ? mv_table_ncm : mv_table_lfp;
    const uint8_t point_count = (uint8_t)(sizeof(soc_table) / sizeof(soc_table[0]));
    uint8_t i;

    if (cell_mv <= mv_table[0])
    {
        return soc_table[0];
    }

    for (i = 1U; i < point_count; ++i)
    {
        if (cell_mv <= mv_table[i])
        {
            const uint16_t mv_lo = mv_table[i - 1U];
            const uint16_t mv_hi = mv_table[i];
            const uint16_t soc_lo = soc_table[i - 1U];
            const uint16_t soc_hi = soc_table[i];
            return (uint16_t)(soc_lo + (((uint32_t)(cell_mv - mv_lo) * (soc_hi - soc_lo)) / (mv_hi - mv_lo)));
        }
    }

    return 1000U;
}

static uint16_t BmsPolicySoc_BlendWeight(const BmsContext *ctx, const BmsConfig *cfg)
{
    uint16_t weight = cfg->soc_relax_blend_permille;

    if (ctx->estimator.rest_seconds >= (cfg->soc_ocv_rest_s * 4U))
    {
        weight = (uint16_t)(weight + 200U);
    }
    else if (ctx->estimator.rest_seconds >= (cfg->soc_ocv_rest_s * 2U))
    {
        weight = (uint16_t)(weight + 100U);
    }

    if (weight > 900U)
    {
        weight = 900U;
    }

    return weight;
}

void BmsPolicySoc_Update(BmsContext *ctx, const BmsConfig *cfg, uint16_t period_ms)
{
    BmsSocChemistry chemistry;
    uint32_t delta_mah_x100;
    uint32_t capacity_mah_x100;
    uint16_t abs_current_ma;
    uint16_t anchor_current_ma;

    if ((ctx == 0) || (cfg == 0) || (!ctx->sample.valid))
    {
        return;
    }

    chemistry = BmsPolicySoc_DetectChemistry(cfg);
    if (ctx->estimator.learned_capacity_mah == 0U)
    {
        ctx->estimator.learned_capacity_mah = cfg->nominal_capacity_mah;
    }

    abs_current_ma = BmsPolicySoc_AbsCurrent(ctx->sample.current_ma);
    anchor_current_ma = (uint16_t)(cfg->current_deadband_ma + (cfg->current_deadband_ma / 2U) + 100U);
    if (abs_current_ma <= cfg->current_deadband_ma)
    {
        ctx->estimator.rest_ms += period_ms;
        ctx->estimator.rest_seconds = ctx->estimator.rest_ms / 1000U;
    }
    else
    {
        ctx->estimator.rest_ms = 0U;
        ctx->estimator.rest_seconds = 0U;
    }

    delta_mah_x100 = ((uint32_t)abs_current_ma * (uint32_t)period_ms * 100U) / 3600000U;
    ctx->estimator.throughput_mah += (delta_mah_x100 / 100U);

    if (ctx->sample.current_ma >= 0)
    {
        ctx->estimator.coulomb_mah_x100 += delta_mah_x100;
    }
    else if (ctx->estimator.coulomb_mah_x100 > delta_mah_x100)
    {
        ctx->estimator.coulomb_mah_x100 -= delta_mah_x100;
        if (ctx->estimator.full_anchor_seen)
        {
            ctx->estimator.discharge_mah_x100_since_full += delta_mah_x100;
        }
    }
    else
    {
        ctx->estimator.coulomb_mah_x100 = 0U;
    }

    capacity_mah_x100 = ctx->estimator.learned_capacity_mah * 100U;
    if (capacity_mah_x100 == 0U)
    {
        return;
    }

    if (ctx->sample.charger_present &&
        (ctx->sample.cell_max_mv >= cfg->soc_full_anchor_mv) &&
        (abs_current_ma <= anchor_current_ma) &&
        (ctx->sample.cell_delta_mv <= (cfg->balance_delta_mv + cfg->balance_release_mv)))
    {
        ctx->estimator.coulomb_mah_x100 = capacity_mah_x100;
        ctx->estimator.soc_permille = 1000U;
        ctx->estimator.full_anchor_seen = true;
        ctx->estimator.empty_anchor_seen = false;
        ctx->estimator.discharge_mah_x100_since_full = 0U;
    }
    else if ((!ctx->sample.charger_present) &&
             (ctx->sample.cell_min_mv <= cfg->soc_empty_anchor_mv) &&
             (ctx->sample.current_ma < 0) &&
             (abs_current_ma <= (anchor_current_ma + 300U)))
    {
        ctx->estimator.coulomb_mah_x100 = 0U;
        ctx->estimator.soc_permille = 0U;
        ctx->estimator.empty_anchor_seen = true;
    }
    else
    {
        if (ctx->estimator.coulomb_mah_x100 > capacity_mah_x100)
        {
            ctx->estimator.coulomb_mah_x100 = capacity_mah_x100;
        }

        ctx->estimator.soc_permille = (uint16_t)((ctx->estimator.coulomb_mah_x100 * 1000U) / capacity_mah_x100);
    }

    if (ctx->estimator.rest_seconds >= cfg->soc_ocv_rest_s)
    {
        const uint16_t ocv_mv = (uint16_t)((ctx->sample.cell_max_mv + ctx->sample.cell_min_mv) / 2U);
        const uint16_t ocv_soc = BmsPolicySoc_FromOcv(chemistry, ocv_mv);
        const uint16_t blend = BmsPolicySoc_BlendWeight(ctx, cfg);
        ctx->estimator.ocv_soc_permille = ocv_soc;
        ctx->estimator.soc_permille = (uint16_t)((((uint32_t)ctx->estimator.soc_permille * (1000U - blend)) +
                                                  ((uint32_t)ocv_soc * blend)) / 1000U);
        ctx->estimator.coulomb_mah_x100 = (capacity_mah_x100 * ctx->estimator.soc_permille) / 1000U;
    }

    ctx->estimator.soc_permille = BmsPolicySoc_ClampPermille(ctx->estimator.soc_permille);
}
