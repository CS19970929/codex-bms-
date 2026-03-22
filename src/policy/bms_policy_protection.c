#include "bms_policy_protection.h"

static BmsFaultLevel BmsPolicyProtection_ClassifyFaults(const BmsFaultBits *faults)
{
    if (faults == 0)
    {
        return BMS_FAULT_LEVEL_NONE;
    }

    if (faults->afe_comm_lost || faults->sensor_fault)
    {
        return BMS_FAULT_LEVEL_FATAL;
    }

    if (faults->short_circuit)
    {
        return BMS_FAULT_LEVEL_LATCH;
    }

    if (faults->cell_ov || faults->cell_uv ||
        faults->chg_oc || faults->dsg_oc ||
        faults->chg_ot || faults->chg_ut ||
        faults->dsg_ot || faults->dsg_ut)
    {
        return BMS_FAULT_LEVEL_PROTECT;
    }

    return BMS_FAULT_LEVEL_NONE;
}

static int16_t BmsPolicy_MinTemp(const BmsSampleData *sample)
{
    uint8_t i;
    int16_t min_temp = 32767;

    if ((sample == 0) || (sample->temp_count == 0U))
    {
        return 0;
    }

    for (i = 0U; i < sample->temp_count; ++i)
    {
        if (sample->temp_dC[i] < min_temp)
        {
            min_temp = sample->temp_dC[i];
        }
    }

    return min_temp;
}

static int16_t BmsPolicy_MaxTemp(const BmsSampleData *sample)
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

static bool BmsPolicy_LatchFault(BmsDebounceCounter *counter,
                                 bool instant_condition,
                                 bool release_condition,
                                 uint16_t period_ms,
                                 uint16_t trip_delay_ms,
                                 uint16_t release_delay_ms)
{
    if (counter == 0)
    {
        return false;
    }

    if (instant_condition)
    {
        counter->release_ms = 0U;
        if (counter->trip_ms < trip_delay_ms)
        {
            counter->trip_ms = (uint16_t)(counter->trip_ms + period_ms);
            if (counter->trip_ms > trip_delay_ms)
            {
                counter->trip_ms = trip_delay_ms;
            }
        }
    }
    else
    {
        counter->trip_ms = 0U;
    }

    if (counter->trip_ms >= trip_delay_ms)
    {
        if (!release_condition)
        {
            counter->release_ms = 0U;
            return true;
        }

        if (counter->release_ms < release_delay_ms)
        {
            counter->release_ms = (uint16_t)(counter->release_ms + period_ms);
            if (counter->release_ms > release_delay_ms)
            {
                counter->release_ms = release_delay_ms;
            }
        }

        return (counter->release_ms < release_delay_ms);
    }

    counter->release_ms = 0U;
    return false;
}

void BmsPolicyProtection_Run(BmsContext *ctx, const BmsConfig *cfg, uint16_t period_ms)
{
    int16_t max_temp;
    int16_t min_temp;
    bool comm_lost;
    bool sensor_fault;
    bool sw_cell_ov;
    bool sw_cell_ov_rel;
    bool sw_cell_uv;
    bool sw_cell_uv_rel;
    bool sw_chg_ot;
    bool sw_chg_ot_rel;
    bool sw_chg_ut;
    bool sw_chg_ut_rel;
    bool sw_dsg_ot;
    bool sw_dsg_ot_rel;
    bool sw_dsg_ut;
    bool sw_dsg_ut_rel;

    if ((ctx == 0) || (cfg == 0))
    {
        return;
    }

    max_temp = BmsPolicy_MaxTemp(&ctx->sample);
    min_temp = BmsPolicy_MinTemp(&ctx->sample);
    comm_lost = ctx->faults.afe_comm_lost || (!ctx->sample.valid);
    sensor_fault = ctx->faults.sensor_fault || (ctx->sample.temp_count == 0U);
    sw_cell_ov = ctx->sample.valid && (ctx->sample.cell_max_mv >= cfg->cell_ov_th_mv);
    sw_cell_ov_rel = ctx->sample.valid && (ctx->sample.cell_max_mv <= cfg->cell_ov_rel_mv);
    sw_cell_uv = ctx->sample.valid && (ctx->sample.cell_min_mv <= cfg->cell_uv_th_mv);
    sw_cell_uv_rel = ctx->sample.valid && (ctx->sample.cell_min_mv >= cfg->cell_uv_rel_mv);
    sw_chg_ot = (ctx->sample.temp_count > 0U) && (max_temp >= cfg->chg_ot_th_dC);
    sw_chg_ot_rel = (ctx->sample.temp_count > 0U) && (max_temp <= cfg->chg_ot_rel_dC);
    sw_chg_ut = (ctx->sample.temp_count > 0U) && (min_temp <= cfg->chg_ut_th_dC);
    sw_chg_ut_rel = (ctx->sample.temp_count > 0U) && (min_temp >= cfg->chg_ut_rel_dC);
    sw_dsg_ot = (ctx->sample.temp_count > 0U) && (max_temp >= cfg->dsg_ot_th_dC);
    sw_dsg_ot_rel = (ctx->sample.temp_count > 0U) && (max_temp <= cfg->dsg_ot_rel_dC);
    sw_dsg_ut = (ctx->sample.temp_count > 0U) && (min_temp <= cfg->dsg_ut_th_dC);
    sw_dsg_ut_rel = (ctx->sample.temp_count > 0U) && (min_temp >= cfg->dsg_ut_rel_dC);

    ctx->faults.cell_ov = BmsPolicy_LatchFault(&ctx->protection_rt.cell_ov,
                                               ctx->faults.cell_ov || sw_cell_ov,
                                               sw_cell_ov_rel,
                                               period_ms,
                                               cfg->fault_trip_delay_ms,
                                               cfg->fault_release_delay_ms);
    ctx->faults.cell_uv = BmsPolicy_LatchFault(&ctx->protection_rt.cell_uv,
                                               ctx->faults.cell_uv || sw_cell_uv,
                                               sw_cell_uv_rel,
                                               period_ms,
                                               cfg->fault_trip_delay_ms,
                                               cfg->fault_release_delay_ms);
    ctx->faults.chg_oc = BmsPolicy_LatchFault(&ctx->protection_rt.chg_oc,
                                              ctx->faults.chg_oc,
                                              (ctx->sample.current_ma <= (int32_t)cfg->current_deadband_ma),
                                              period_ms,
                                              cfg->fault_trip_delay_ms,
                                              cfg->fault_release_delay_ms);
    ctx->faults.dsg_oc = BmsPolicy_LatchFault(&ctx->protection_rt.dsg_oc,
                                              ctx->faults.dsg_oc,
                                              (ctx->sample.current_ma >= -(int32_t)cfg->current_deadband_ma),
                                              period_ms,
                                              cfg->fault_trip_delay_ms,
                                              cfg->fault_release_delay_ms);
    ctx->faults.short_circuit = BmsPolicy_LatchFault(&ctx->protection_rt.short_circuit,
                                                     ctx->faults.short_circuit,
                                                     (ctx->sample.current_ma >= -(int32_t)cfg->current_deadband_ma),
                                                     period_ms,
                                                     cfg->fault_trip_delay_ms,
                                                     cfg->fault_release_delay_ms);
    ctx->faults.chg_ot = BmsPolicy_LatchFault(&ctx->protection_rt.chg_ot,
                                              ctx->faults.chg_ot || sw_chg_ot,
                                              sw_chg_ot_rel,
                                              period_ms,
                                              cfg->fault_trip_delay_ms,
                                              cfg->fault_release_delay_ms);
    ctx->faults.chg_ut = BmsPolicy_LatchFault(&ctx->protection_rt.chg_ut,
                                              ctx->faults.chg_ut || sw_chg_ut,
                                              sw_chg_ut_rel,
                                              period_ms,
                                              cfg->fault_trip_delay_ms,
                                              cfg->fault_release_delay_ms);
    ctx->faults.dsg_ot = BmsPolicy_LatchFault(&ctx->protection_rt.dsg_ot,
                                              ctx->faults.dsg_ot || sw_dsg_ot,
                                              sw_dsg_ot_rel,
                                              period_ms,
                                              cfg->fault_trip_delay_ms,
                                              cfg->fault_release_delay_ms);
    ctx->faults.dsg_ut = BmsPolicy_LatchFault(&ctx->protection_rt.dsg_ut,
                                              ctx->faults.dsg_ut || sw_dsg_ut,
                                              sw_dsg_ut_rel,
                                              period_ms,
                                              cfg->fault_trip_delay_ms,
                                              cfg->fault_release_delay_ms);
    ctx->faults.sensor_fault = BmsPolicy_LatchFault(&ctx->protection_rt.sensor_fault,
                                                    sensor_fault,
                                                    !sensor_fault,
                                                    period_ms,
                                                    cfg->fault_trip_delay_ms,
                                                    cfg->fault_release_delay_ms);
    ctx->faults.afe_comm_lost = BmsPolicy_LatchFault(&ctx->protection_rt.afe_comm_lost,
                                                     comm_lost,
                                                     !comm_lost,
                                                     period_ms,
                                                     cfg->fault_trip_delay_ms,
                                                     cfg->fault_release_delay_ms);

    ctx->actuator.chg_enable = !(ctx->faults.afe_comm_lost ||
                                 ctx->faults.sensor_fault ||
                                 ctx->faults.cell_ov ||
                                 ctx->faults.chg_oc ||
                                 ctx->faults.chg_ot ||
                                 ctx->faults.chg_ut);

    ctx->actuator.dsg_enable = !(ctx->faults.afe_comm_lost ||
                                 ctx->faults.sensor_fault ||
                                 ctx->faults.cell_uv ||
                                 ctx->faults.dsg_oc ||
                                 ctx->faults.short_circuit ||
                                 ctx->faults.dsg_ot ||
                                 ctx->faults.dsg_ut);

    ctx->fault_level = BmsPolicyProtection_ClassifyFaults(&ctx->faults);
    ctx->manual_recovery_required = (ctx->fault_level >= BMS_FAULT_LEVEL_LATCH);
}

BmsFaultLevel BmsPolicyProtection_Classify(const BmsContext *ctx)
{
    if (ctx == 0)
    {
        return BMS_FAULT_LEVEL_NONE;
    }

    return BmsPolicyProtection_ClassifyFaults(&ctx->faults);
}
