#include "bms_algo.h"

static uint16_t BmsAlgo_ClampU16(uint16_t value, uint16_t min_value, uint16_t max_value)
{
    if (value < min_value)
    {
        return min_value;
    }

    if (value > max_value)
    {
        return max_value;
    }

    return value;
}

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

void BmsAlgo_EvaluateProtection(BmsContext *ctx, const BmsConfig *cfg)
{
    uint8_t i;

    if ((ctx == 0) || (cfg == 0))
    {
        return;
    }

    ctx->faults.cell_ov = (ctx->sample.cell_max_mv >= cfg->cell_ov_th_mv);
    ctx->faults.cell_uv = (ctx->sample.cell_min_mv <= cfg->cell_uv_th_mv);

    ctx->faults.chg_ot = false;
    ctx->faults.chg_ut = false;
    ctx->faults.dsg_ot = false;
    ctx->faults.dsg_ut = false;

    for (i = 0U; i < ctx->sample.temp_count; ++i)
    {
        const int16_t temp_dC = ctx->sample.temp_dC[i];
        if (temp_dC >= cfg->chg_ot_th_dC)
        {
            ctx->faults.chg_ot = true;
        }
        if (temp_dC <= cfg->chg_ut_th_dC)
        {
            ctx->faults.chg_ut = true;
        }
        if (temp_dC >= cfg->dsg_ot_th_dC)
        {
            ctx->faults.dsg_ot = true;
        }
        if (temp_dC <= cfg->dsg_ut_th_dC)
        {
            ctx->faults.dsg_ut = true;
        }
    }

    if (ctx->faults.cell_ov || ctx->faults.chg_ot || ctx->faults.chg_ut || ctx->faults.afe_comm_lost)
    {
        ctx->actuator.chg_enable = false;
    }

    if (ctx->faults.cell_uv || ctx->faults.dsg_ot || ctx->faults.dsg_ut || ctx->faults.short_circuit || ctx->faults.afe_comm_lost)
    {
        ctx->actuator.dsg_enable = false;
    }

    if ((!ctx->faults.cell_ov) && (ctx->sample.cell_max_mv <= cfg->cell_ov_rel_mv) &&
        (!ctx->faults.chg_ot) && (!ctx->faults.chg_ut) && (!ctx->faults.afe_comm_lost))
    {
        ctx->actuator.chg_enable = true;
    }

    if ((!ctx->faults.cell_uv) && (ctx->sample.cell_min_mv >= cfg->cell_uv_rel_mv) &&
        (!ctx->faults.dsg_ot) && (!ctx->faults.dsg_ut) && (!ctx->faults.short_circuit) &&
        (!ctx->faults.afe_comm_lost))
    {
        ctx->actuator.dsg_enable = true;
    }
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
    else if (ctx->faults.cell_ov || ctx->faults.cell_uv || ctx->faults.short_circuit || ctx->faults.afe_comm_lost)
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

void BmsAlgo_UpdateSoc(BmsContext *ctx, const BmsConfig *cfg, uint16_t period_ms)
{
    int32_t abs_current_ma;
    uint32_t delta_mah_x100;
    uint32_t capacity_mah_x100;

    if ((ctx == 0) || (cfg == 0) || (cfg->nominal_capacity_mah == 0U))
    {
        return;
    }

    abs_current_ma = ctx->sample.current_ma;
    if (abs_current_ma < 0)
    {
        abs_current_ma = -abs_current_ma;
    }

    if ((uint16_t)abs_current_ma <= cfg->current_deadband_ma)
    {
        ctx->estimator.rest_seconds++;
    }
    else
    {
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
    }
    else
    {
        ctx->estimator.coulomb_mah_x100 = 0U;
    }

    capacity_mah_x100 = (uint32_t)cfg->nominal_capacity_mah * 100U;
    if (ctx->estimator.coulomb_mah_x100 > capacity_mah_x100)
    {
        ctx->estimator.coulomb_mah_x100 = capacity_mah_x100;
    }

    ctx->estimator.soc_permille = (uint16_t)((ctx->estimator.coulomb_mah_x100 * 1000U) / capacity_mah_x100);

    if ((ctx->sample.current_ma >= -(int32_t)cfg->current_deadband_ma) &&
        (ctx->sample.current_ma <= (int32_t)cfg->current_deadband_ma) &&
        (ctx->estimator.rest_seconds >= 1800U))
    {
        uint16_t ocv_soc_permille;
        if (ctx->sample.cell_min_mv >= 3400U)
        {
            ocv_soc_permille = 900U;
        }
        else if (ctx->sample.cell_min_mv >= 3300U)
        {
            ocv_soc_permille = 700U;
        }
        else if (ctx->sample.cell_min_mv >= 3200U)
        {
            ocv_soc_permille = 450U;
        }
        else if (ctx->sample.cell_min_mv >= 3000U)
        {
            ocv_soc_permille = 200U;
        }
        else
        {
            ocv_soc_permille = 50U;
        }

        ctx->estimator.soc_permille = (uint16_t)(((uint32_t)ctx->estimator.soc_permille * 7U + ocv_soc_permille * 3U) / 10U);
        ctx->estimator.coulomb_mah_x100 = ((uint32_t)cfg->nominal_capacity_mah * ctx->estimator.soc_permille) / 10U;
    }

    ctx->estimator.soc_permille = BmsAlgo_ClampU16(ctx->estimator.soc_permille, 0U, 1000U);
}

void BmsAlgo_UpdateSoh(BmsContext *ctx, const BmsConfig *cfg)
{
    uint32_t learned_capacity_mah;

    if ((ctx == 0) || (cfg == 0) || (cfg->design_capacity_mah == 0U))
    {
        return;
    }

    ctx->estimator.cycle_count_x100 = ctx->estimator.throughput_mah / (2U * (uint32_t)cfg->nominal_capacity_mah);

    learned_capacity_mah = cfg->nominal_capacity_mah;
    if (ctx->estimator.cycle_count_x100 > 50000U)
    {
        learned_capacity_mah = cfg->soh_learn_floor_mah;
    }
    else if (ctx->estimator.cycle_count_x100 > 0U)
    {
        const uint32_t fade = ctx->estimator.cycle_count_x100 / 20U;
        if (cfg->nominal_capacity_mah > fade)
        {
            learned_capacity_mah = cfg->nominal_capacity_mah - fade;
        }
        if (learned_capacity_mah < cfg->soh_learn_floor_mah)
        {
            learned_capacity_mah = cfg->soh_learn_floor_mah;
        }
    }

    ctx->estimator.soh_permille = (uint16_t)((learned_capacity_mah * 1000U) / cfg->design_capacity_mah);
    ctx->estimator.soh_permille = BmsAlgo_ClampU16(ctx->estimator.soh_permille, 0U, 1000U);
}

uint32_t BmsAlgo_BuildBalanceMask(BmsContext *ctx, const BmsConfig *cfg)
{
    uint8_t i;
    uint32_t mask = 0U;
    uint32_t avg_mv;

    if ((ctx == 0) || (cfg == 0) || (!ctx->sample.valid) || (ctx->sample.cell_count == 0U))
    {
        return 0U;
    }

    if (!ctx->balance_allowed || (ctx->power_state != BMS_POWER_ACTIVE))
    {
        return 0U;
    }

    if (ctx->faults.cell_ov || ctx->faults.cell_uv || ctx->faults.afe_comm_lost)
    {
        return 0U;
    }

    if (ctx->sample.cell_min_mv < cfg->balance_start_mv)
    {
        return 0U;
    }

    if (ctx->sample.cell_delta_mv < cfg->balance_delta_mv)
    {
        return 0U;
    }

    avg_mv = ctx->sample.pack_mv / ctx->sample.cell_count;
    for (i = 0U; i < ctx->sample.cell_count; ++i)
    {
        if ((ctx->sample.cell_mv[i] > avg_mv + cfg->balance_release_mv) && (i < 32U))
        {
            mask |= (1UL << i);
        }
    }

    return mask;
}

BmsPowerState BmsAlgo_DecidePowerState(BmsContext *ctx, const BmsConfig *cfg)
{
    if ((ctx == 0) || (cfg == 0))
    {
        return BMS_POWER_ACTIVE;
    }

    if (ctx->run_state == BMS_RUN_SHIP)
    {
        return BMS_POWER_SHIP;
    }

    if (ctx->comm_active || (ctx->sample.current_ma > (int32_t)cfg->current_deadband_ma) ||
        (ctx->sample.current_ma < -(int32_t)cfg->current_deadband_ma) || ctx->sample.charger_present)
    {
        ctx->idle_seconds = 0U;
        ctx->quiet_seconds = 0U;
        return BMS_POWER_ACTIVE;
    }

    ctx->idle_seconds++;
    ctx->quiet_seconds++;

    if (ctx->quiet_seconds >= cfg->sleep_entry_delay_s)
    {
        return BMS_POWER_SLEEP;
    }

    if (ctx->idle_seconds >= cfg->idle_entry_delay_s)
    {
        return BMS_POWER_IDLE;
    }

    return BMS_POWER_ACTIVE;
}
