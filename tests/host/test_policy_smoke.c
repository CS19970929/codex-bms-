#include "bms_cfg.h"
#include "bms_event_log.h"
#include "bms_nvram.h"
#include "bms_nvram_flash_port.h"
#include "bms_param_profile.h"
#include "bms_policy_balance.h"
#include "bms_policy_power.h"
#include "bms_policy_protection.h"
#include "bms_policy_soc.h"
#include "bms_policy_soh.h"

#include <assert.h>
#include <string.h>

static void Test_ProtectionShouldTripCellOv(void)
{
    BmsContext ctx;
    BmsConfig cfg = BMS_DEFAULT_CONFIG;

    memset(&ctx, 0, sizeof(ctx));
    ctx.sample.valid = true;
    ctx.sample.cell_count = 16U;
    ctx.sample.temp_count = 2U;
    ctx.sample.cell_max_mv = 4250U;
    ctx.sample.cell_min_mv = 3500U;
    ctx.sample.temp_dC[0] = 250;
    ctx.sample.temp_dC[1] = 260;

    BmsPolicyProtection_Run(&ctx, &cfg, 100U);
    BmsPolicyProtection_Run(&ctx, &cfg, 100U);
    BmsPolicyProtection_Run(&ctx, &cfg, 100U);

    assert(ctx.faults.cell_ov);
    assert(!ctx.actuator.chg_enable);
}

static void Test_BalanceShouldEnableOnRest(void)
{
    BmsContext ctx;
    BmsConfig cfg = BMS_DEFAULT_CONFIG;
    uint32_t mask;

    memset(&ctx, 0, sizeof(ctx));
    ctx.balance_allowed = true;
    ctx.power_state = BMS_POWER_ACTIVE;
    ctx.sample.valid = true;
    ctx.sample.cell_count = 4U;
    ctx.sample.pack_mv = 14020U;
    ctx.sample.cell_min_mv = 3490U;
    ctx.sample.cell_delta_mv = 30U;
    ctx.sample.cell_mv[0] = 3520U;
    ctx.sample.cell_mv[1] = 3490U;
    ctx.sample.cell_mv[2] = 3500U;
    ctx.sample.cell_mv[3] = 3510U;
    ctx.estimator.rest_seconds = cfg.balance_min_rest_s;

    mask = BmsPolicyBalance_BuildMask(&ctx, &cfg, 500U);
    assert(mask != 0U);
}

static void Test_SocSohShouldConverge(void)
{
    BmsContext ctx;
    BmsConfig cfg = BMS_DEFAULT_CONFIG;

    memset(&ctx, 0, sizeof(ctx));
    ctx.sample.valid = true;
    ctx.sample.cell_count = 16U;
    ctx.sample.temp_count = 2U;
    ctx.estimator.learned_capacity_mah = cfg.nominal_capacity_mah;
    ctx.sample.cell_max_mv = cfg.soc_full_anchor_mv;
    ctx.sample.cell_min_mv = cfg.soc_full_anchor_mv;
    ctx.sample.charger_present = true;
    BmsPolicySoc_Update(&ctx, &cfg, 500U);
    assert(ctx.estimator.soc_permille == 1000U);

    ctx.sample.charger_present = false;
    ctx.sample.current_ma = -1000;
    ctx.sample.cell_min_mv = cfg.soc_empty_anchor_mv;
    BmsPolicySoc_Update(&ctx, &cfg, 500U);
    assert(ctx.estimator.soc_permille == 0U);

    ctx.estimator.full_anchor_seen = true;
    ctx.estimator.empty_anchor_seen = true;
    ctx.estimator.discharge_mah_x100_since_full = cfg.nominal_capacity_mah * 100U;
    BmsPolicySoh_Update(&ctx, &cfg);
    assert(ctx.estimator.soh_permille > 0U);
}

static void Test_PowerShouldStayActiveWhenCharging(void)
{
    BmsContext ctx;
    BmsConfig cfg = BMS_DEFAULT_CONFIG;

    memset(&ctx, 0, sizeof(ctx));
    ctx.sample.charger_present = true;
    assert(BmsPolicyPower_Decide(&ctx, &cfg) == BMS_POWER_ACTIVE);
}

static void Test_NvramShouldRoundTrip(void)
{
    BmsConfig cfg = BMS_DEFAULT_CONFIG;
    BmsEstimator estimator;
    BmsConfig loaded_cfg;
    BmsEstimator loaded_estimator;

    memset(&estimator, 0, sizeof(estimator));
    memset(&loaded_cfg, 0, sizeof(loaded_cfg));
    memset(&loaded_estimator, 0, sizeof(loaded_estimator));

    estimator.soc_permille = 678U;
    estimator.soh_permille = 912U;
    estimator.learned_capacity_mah = 88888U;

    assert(BmsNvram_Save(&cfg, &estimator));
    assert(BmsNvram_Load(&loaded_cfg, &loaded_estimator));
    assert(loaded_cfg.nominal_capacity_mah == cfg.nominal_capacity_mah);
    assert(loaded_estimator.soc_permille == estimator.soc_permille);
    assert(loaded_estimator.learned_capacity_mah == estimator.learned_capacity_mah);

    estimator.soc_permille = 345U;
    assert(BmsNvram_Save(&cfg, &estimator));
    memset(&loaded_estimator, 0, sizeof(loaded_estimator));
    assert(BmsNvram_Load(&loaded_cfg, &loaded_estimator));
    assert(loaded_estimator.soc_permille == 345U);
}

static void Test_EventLogShouldCaptureTransitions(void)
{
    BmsContext ctx;
    BmsEventRecord record;

    memset(&ctx, 0, sizeof(ctx));
    BmsEventLog_Init();

    ctx.uptime_s = 12U;
    ctx.faults.cell_ov = true;
    ctx.sample.cell_max_mv = 4250U;
    BmsEventLog_CaptureFaultTransitions(&ctx);
    assert(BmsEventLog_GetCount() == 1U);
    assert(BmsEventLog_GetLatest(0U, &record));
    assert(record.code == BMS_EVENT_CELL_OV);

    ctx.power_state = BMS_POWER_SLEEP;
    ctx.actuator.balance_mask = 0x0003U;
    BmsEventLog_CaptureStateTransitions(&ctx);
    assert(BmsEventLog_GetLatest(0U, &record));
    assert(record.code == BMS_EVENT_BALANCE_STATE_CHANGE);
    assert(BmsEventLog_GetLatest(1U, &record));
    assert(record.code == BMS_EVENT_POWER_STATE_CHANGE);
}

static void Test_ParamProfileShouldProvideVariants(void)
{
    const BmsParamProfile *default_profile = BmsParamProfile_GetDefault();
    const BmsParamProfile *ncm_profile = BmsParamProfile_Get(BMS_PROFILE_NCM_13S_20AH);

    assert(default_profile != 0);
    assert(default_profile->series_cells == 16U);
    assert(default_profile->config.nominal_capacity_mah == 100000U);

    assert(ncm_profile != 0);
    assert(ncm_profile->chemistry == BMS_CHEM_NCM);
    assert(ncm_profile->config.cell_ov_th_mv == 4250U);
}

static void Test_FaultSeverityShouldClassify(void)
{
    BmsContext ctx;
    BmsConfig cfg = BMS_DEFAULT_CONFIG;

    memset(&ctx, 0, sizeof(ctx));
    ctx.sample.valid = true;
    ctx.sample.cell_count = 16U;
    ctx.sample.temp_count = 2U;
    ctx.sample.cell_max_mv = 3500U;
    ctx.sample.cell_min_mv = 3400U;
    ctx.sample.temp_dC[0] = 250;
    ctx.sample.temp_dC[1] = 260;

    ctx.faults.short_circuit = true;
    BmsPolicyProtection_Run(&ctx, &cfg, 100U);
    assert(ctx.fault_level == BMS_FAULT_LEVEL_LATCH);
    assert(ctx.manual_recovery_required);

    memset(&ctx, 0, sizeof(ctx));
    ctx.sample.valid = false;
    ctx.faults.afe_comm_lost = true;
    BmsPolicyProtection_Run(&ctx, &cfg, 100U);
    assert(ctx.fault_level == BMS_FAULT_LEVEL_FATAL);
}

static void Test_FlashBackendShouldExposeLayout(void)
{
    const BmsNvramBackend *backend = BmsNvramFlash_GetBackend();
    const BmsNvramFlashLayout *layout = BmsNvramFlash_GetLayout();

    assert(backend != 0);
    assert(layout != 0);
    assert(layout->slot1_addr > layout->slot0_addr);
    assert(layout->page_size != 0U);
}

int main(void)
{
    Test_ProtectionShouldTripCellOv();
    Test_BalanceShouldEnableOnRest();
    Test_SocSohShouldConverge();
    Test_PowerShouldStayActiveWhenCharging();
    Test_NvramShouldRoundTrip();
    Test_EventLogShouldCaptureTransitions();
    Test_ParamProfileShouldProvideVariants();
    Test_FaultSeverityShouldClassify();
    Test_FlashBackendShouldExposeLayout();
    return 0;
}
