#include "bms_policy_power.h"

BmsPowerState BmsPolicyPower_Decide(BmsContext *ctx, const BmsConfig *cfg)
{
    const int32_t sleep_current = (int32_t)cfg->sleep_current_th_ma;

    if ((ctx == 0) || (cfg == 0))
    {
        return BMS_POWER_ACTIVE;
    }

    if (ctx->power_state == BMS_POWER_SHIP)
    {
        return BMS_POWER_SHIP;
    }

    if (ctx->comm_active || ctx->sample.charger_present || (ctx->actuator.balance_mask != 0U) ||
        (ctx->sample.current_ma > sleep_current) || (ctx->sample.current_ma < -sleep_current))
    {
        ctx->idle_seconds = 0U;
        ctx->quiet_seconds = 0U;
        return BMS_POWER_ACTIVE;
    }

    if (ctx->faults.afe_comm_lost || ctx->faults.sensor_fault)
    {
        ctx->idle_seconds = 0U;
        ctx->quiet_seconds = 0U;
        return BMS_POWER_ACTIVE;
    }

    ctx->idle_seconds++;
    ctx->quiet_seconds++;

    if (ctx->quiet_seconds >= (uint16_t)(cfg->sleep_entry_delay_s * 10U))
    {
        return BMS_POWER_SLEEP;
    }

    if (ctx->idle_seconds >= (uint16_t)(cfg->idle_entry_delay_s * 10U))
    {
        return BMS_POWER_IDLE;
    }

    return BMS_POWER_ACTIVE;
}
