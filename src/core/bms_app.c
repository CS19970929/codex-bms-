#include "bms_app.h"
#include "bms_afe.h"
#include "bms_algo.h"
#include "bms_policy_balance.h"
#include "bms_policy_power.h"
#include "bms_policy_protection.h"
#include "bms_policy_soc.h"
#include "bms_policy_soh.h"
#include "bms_param_profile.h"
#include "bms_event_log.h"
#include "bms_nvram.h"
#include "bms_board.h"

#include <string.h>

static BmsContext g_bms_ctx;
static BmsConfig g_bms_cfg = BMS_DEFAULT_CONFIG;
static uint8_t g_bms_save_divider;
static BmsPowerState g_bms_applied_power_state = BMS_POWER_ACTIVE;
static uint32_t g_bms_sleep_poll_deadline_ms;
static uint32_t g_bms_sleep_awake_until_ms;

enum
{
    BMS_SLEEP_POLL_INTERVAL_MS = 5000U,
    BMS_SLEEP_WAKE_WINDOW_MS = 1500U
};

static uint16_t BmsApp_GetSleepPollIntervalMs(void)
{
    return (g_bms_cfg.sleep_poll_interval_ms != 0U) ?
           g_bms_cfg.sleep_poll_interval_ms :
           (uint16_t)BMS_SLEEP_POLL_INTERVAL_MS;
}

static uint16_t BmsApp_GetSleepWakeWindowMs(void)
{
    return (g_bms_cfg.sleep_wake_window_ms != 0U) ?
           g_bms_cfg.sleep_wake_window_ms :
           (uint16_t)BMS_SLEEP_WAKE_WINDOW_MS;
}

static bool BmsApp_IsTimeDue(uint32_t now_ms, uint32_t deadline_ms)
{
    return ((int32_t)(now_ms - deadline_ms) >= 0);
}

static void BmsApp_ScheduleNextSleepPoll(uint32_t now_ms)
{
    g_bms_sleep_poll_deadline_ms = now_ms + (uint32_t)BmsApp_GetSleepPollIntervalMs();
}

static void BmsApp_OpenSleepWakeWindow(uint32_t now_ms)
{
    g_bms_sleep_awake_until_ms = now_ms + (uint32_t)BmsApp_GetSleepWakeWindowMs();
}

static bool BmsApp_ShouldRunSleepService(uint32_t now_ms)
{
    if (g_bms_ctx.power_state != BMS_POWER_SLEEP)
    {
        return true;
    }

    if (g_bms_ctx.comm_active)
    {
        return true;
    }

    return BmsApp_IsTimeDue(now_ms, g_bms_sleep_poll_deadline_ms) ||
           !BmsApp_IsTimeDue(now_ms, g_bms_sleep_awake_until_ms);
}

static BmsBoardWakeSource BmsApp_DetectWakeSource(void)
{
    BmsBoardWakeSource source = BmsBoard_GetAndClearWakeSource();

    if (source != BMS_BOARD_WAKE_NONE)
    {
        return source;
    }

    if (g_bms_ctx.comm_active)
    {
        return BMS_BOARD_WAKE_COMM;
    }

    return BMS_BOARD_WAKE_PERIODIC;
}

static void BmsApp_ApplyPowerState(void)
{
    const bool state_changed = (g_bms_applied_power_state != g_bms_ctx.power_state);
    const uint32_t now_ms = BmsBoard_GetMsTick();

    if (state_changed)
    {
        if (g_bms_ctx.power_state == BMS_POWER_ACTIVE)
        {
            BmsEventLog_PushWakeup(g_bms_ctx.uptime_s,
                                   g_bms_applied_power_state,
                                   BmsApp_DetectWakeSource());
            BmsBoard_NotifyWakeup(g_bms_applied_power_state);
        }
        else
        {
            BmsBoard_PreparePowerState(g_bms_ctx.power_state);
        }

        if (g_bms_ctx.power_state == BMS_POWER_SLEEP)
        {
            BmsApp_ScheduleNextSleepPoll(now_ms);
            g_bms_sleep_awake_until_ms = now_ms;
        }
    }

    switch (g_bms_ctx.power_state)
    {
    case BMS_POWER_ACTIVE:
        if (state_changed)
        {
            (void)BmsAfe_Wake();
        }
        break;

    case BMS_POWER_IDLE:
        if (state_changed)
        {
            (void)BmsAfe_EnterIdle();
        }
        BmsBoard_EnterLowPower(BMS_POWER_IDLE);
        break;

    case BMS_POWER_SLEEP:
        g_bms_ctx.actuator.balance_mask = 0U;
        (void)BmsAfe_SetBalanceMask(0U);
        if (state_changed)
        {
            (void)BmsAfe_EnterSleep();
        }
        BmsBoard_EnterLowPower(BMS_POWER_SLEEP);
        break;

    case BMS_POWER_SHIP:
        if (state_changed)
        {
            g_bms_ctx.actuator.balance_mask = 0U;
            g_bms_ctx.actuator.chg_enable = false;
            g_bms_ctx.actuator.dsg_enable = false;
            (void)BmsAfe_SetBalanceMask(0U);
            (void)BmsAfe_SetChargeEnable(false);
            (void)BmsAfe_SetDischargeEnable(false);
            (void)BmsAfe_EnterShip();
            BmsEventLog_PushShipEnter(g_bms_ctx.uptime_s, g_bms_applied_power_state);
            BmsBoard_EnterShipMode();
        }
        break;

    default:
        break;
    }

    g_bms_applied_power_state = g_bms_ctx.power_state;
}

void BmsApp_Init(BmsAfeType afe_type)
{
    const BmsParamProfile *default_profile = BmsParamProfile_GetDefault();

    memset(&g_bms_ctx, 0, sizeof(g_bms_ctx));
    if (default_profile != 0)
    {
        g_bms_cfg = default_profile->config;
    }

    g_bms_ctx.afe_type = afe_type;
    g_bms_ctx.power_state = BMS_POWER_ACTIVE;
    g_bms_ctx.run_state = BMS_RUN_BOOT;
    g_bms_ctx.actuator.chg_enable = true;
    g_bms_ctx.actuator.dsg_enable = true;
    g_bms_ctx.actuator.power_state = BMS_POWER_ACTIVE;
    g_bms_ctx.balance_allowed = true;
    g_bms_ctx.estimator.soc_permille = 500U;
    g_bms_ctx.estimator.soh_permille = 1000U;
    g_bms_ctx.estimator.learned_capacity_mah = g_bms_cfg.nominal_capacity_mah;
    g_bms_ctx.estimator.coulomb_mah_x100 = (uint32_t)g_bms_cfg.nominal_capacity_mah * 50U;
    g_bms_applied_power_state = BMS_POWER_ACTIVE;
    g_bms_sleep_poll_deadline_ms = 0U;
    g_bms_sleep_awake_until_ms = 0U;

    BmsEventLog_Init();
    BmsNvram_InitRuntime();
    (void)BmsNvram_Load(&g_bms_cfg, &g_bms_ctx.estimator);
    BmsEventLog_Push(g_bms_ctx.uptime_s, BMS_EVENT_BOOT, (uint16_t)afe_type, g_bms_cfg.nominal_capacity_mah);

    BmsAfe_RegisterBuiltinDrivers();
    (void)BmsAfe_Select(afe_type);
    (void)BmsAfe_Init();
}

void BmsApp_Task10ms(void)
{
    BmsBoardCommStatus comm_status;
    const uint32_t now_ms = BmsBoard_GetMsTick();

    BmsBoard_CommGetStatus(&comm_status);
    g_bms_ctx.comm_active = comm_status.tx_busy || comm_status.wake_event || (comm_status.rx_pending_bytes != 0U);

    if (g_bms_ctx.comm_active)
    {
        BmsApp_OpenSleepWakeWindow(now_ms);
    }
}

void BmsApp_Task100ms(void)
{
    const uint32_t now_ms = BmsBoard_GetMsTick();

    if (!BmsApp_ShouldRunSleepService(now_ms))
    {
        BmsApp_ApplyPowerState();
        return;
    }

    memset(&g_bms_ctx.faults, 0, sizeof(g_bms_ctx.faults));

    if (!BmsAfe_Sample(&g_bms_ctx.sample, &g_bms_ctx.faults))
    {
        g_bms_ctx.sample.valid = false;
        g_bms_ctx.faults.afe_comm_lost = true;
    }
    else
    {
        g_bms_ctx.sample.valid = true;
        BmsAlgo_RefreshDerivedData(&g_bms_ctx.sample);
    }

    BmsPolicyProtection_Run(&g_bms_ctx, &g_bms_cfg, 100U);
    BmsAlgo_UpdateRunState(&g_bms_ctx);
    BmsEventLog_CaptureFaultTransitions(&g_bms_ctx);

    g_bms_ctx.power_state = BmsPolicyPower_Decide(&g_bms_ctx, &g_bms_cfg);
    g_bms_ctx.actuator.power_state = g_bms_ctx.power_state;

    if (g_bms_ctx.power_state == BMS_POWER_SLEEP)
    {
        BmsApp_ScheduleNextSleepPoll(now_ms);
    }

    (void)BmsAfe_SetChargeEnable(g_bms_ctx.actuator.chg_enable);
    (void)BmsAfe_SetDischargeEnable(g_bms_ctx.actuator.dsg_enable);
    BmsApp_ApplyPowerState();
}

void BmsApp_Task500ms(void)
{
    g_bms_ctx.actuator.balance_mask = BmsPolicyBalance_BuildMask(&g_bms_ctx, &g_bms_cfg, 500U);
    (void)BmsAfe_SetBalanceMask(g_bms_ctx.actuator.balance_mask);
    BmsPolicySoc_Update(&g_bms_ctx, &g_bms_cfg, 500U);
    BmsEventLog_CaptureStateTransitions(&g_bms_ctx);
}

void BmsApp_Task1s(void)
{
    g_bms_ctx.uptime_s++;
    BmsPolicySoh_Update(&g_bms_ctx, &g_bms_cfg);
    (void)BmsNvram_ServiceDeferred(&g_bms_cfg, &g_bms_ctx.estimator, 1000U);

    g_bms_save_divider++;
    if (g_bms_save_divider >= 60U)
    {
        g_bms_save_divider = 0U;
        (void)BmsNvram_Save(&g_bms_cfg, &g_bms_ctx.estimator);
    }
}

const BmsContext *BmsApp_GetContext(void)
{
    return &g_bms_ctx;
}

BmsContext *BmsApp_GetContextMutable(void)
{
    return &g_bms_ctx;
}

const BmsConfig *BmsApp_GetConfig(void)
{
    return &g_bms_cfg;
}

BmsConfig *BmsApp_GetConfigMutable(void)
{
    return &g_bms_cfg;
}

void BmsApp_SetCommActive(bool active)
{
    g_bms_ctx.comm_active = active;
}

void BmsApp_ResetEventLog(void)
{
    BmsEventLog_Init();
    BmsEventLog_Push(g_bms_ctx.uptime_s, BMS_EVENT_BOOT, (uint16_t)g_bms_ctx.afe_type, g_bms_cfg.nominal_capacity_mah);
}

void BmsApp_SetSocPermille(uint16_t soc_permille)
{
    if (soc_permille > 1000U)
    {
        soc_permille = 1000U;
    }

    g_bms_ctx.estimator.soc_permille = soc_permille;
    g_bms_ctx.estimator.coulomb_mah_x100 = ((uint32_t)g_bms_ctx.estimator.learned_capacity_mah * 100U * soc_permille) / 1000U;
}

void BmsApp_SetChargeDischargeEnable(bool chg_enable, bool dsg_enable)
{
    g_bms_ctx.actuator.chg_enable = chg_enable;
    g_bms_ctx.actuator.dsg_enable = dsg_enable;
    (void)BmsAfe_SetChargeEnable(chg_enable);
    (void)BmsAfe_SetDischargeEnable(dsg_enable);
}
