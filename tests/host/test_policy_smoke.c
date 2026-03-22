#include "bms_cfg.h"
#include "bms_nvram.h"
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
}

int main(void)
{
    Test_ProtectionShouldTripCellOv();
    Test_BalanceShouldEnableOnRest();
    Test_SocSohShouldConverge();
    Test_PowerShouldStayActiveWhenCharging();
    Test_NvramShouldRoundTrip();
    return 0;
}
