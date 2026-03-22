#include "bms_policy_power.h"

BmsPowerState BmsPolicyPower_Decide(BmsContext *ctx, const BmsConfig *cfg)
{
    const int32_t sleep_current = (int32_t)cfg->sleep_current_th_ma;
    const bool current_quiet = (ctx->sample.current_ma <= sleep_current) && (ctx->sample.current_ma >= -sleep_current);
    const bool transport_ready = !ctx->sample.charger_present && !ctx->sample.load_present;
    const bool can_idle = current_quiet && transport_ready && !ctx->comm_active && (ctx->actuator.balance_mask == 0U);
    const bool can_sleep = can_idle && (ctx->run_state == BMS_RUN_BOOT || ctx->run_state == BMS_RUN_STANDBY);

    if ((ctx == 0) || (cfg == 0))
    {
        return BMS_POWER_ACTIVE;
    }

    if (ctx->power_state == BMS_POWER_SHIP)
    {
        return BMS_POWER_SHIP;
    }

    if (!ctx->sample.valid || ctx->manual_recovery_required)
    {
        ctx->idle_seconds = 0U;
        ctx->quiet_seconds = 0U;
        return BMS_POWER_ACTIVE;
    }

    if (ctx->faults.afe_comm_lost || ctx->faults.sensor_fault || (ctx->fault_level >= BMS_FAULT_LEVEL_PROTECT))
    {
        ctx->idle_seconds = 0U;
        ctx->quiet_seconds = 0U;
        return BMS_POWER_ACTIVE;
    }

    if (!can_idle)
    {
        ctx->idle_seconds = 0U;
        ctx->quiet_seconds = 0U;
        return BMS_POWER_ACTIVE;
    }

    ctx->idle_seconds++;
    if (can_sleep)
    {
        ctx->quiet_seconds++;
    }
    else
    {
        ctx->quiet_seconds = 0U;
    }

    if (can_sleep && (ctx->quiet_seconds >= (uint16_t)(cfg->sleep_entry_delay_s * 10U)))
    {
        return BMS_POWER_SLEEP;
    }

    if (ctx->idle_seconds >= (uint16_t)(cfg->idle_entry_delay_s * 10U))
    {
        return BMS_POWER_IDLE;
    }

    return BMS_POWER_ACTIVE;
}
