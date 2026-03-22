#include "bms_afe.h"
#include "bms_bq76940_bridge.h"

#include <string.h>

static bool BmsAfeBq76940_Init(void) { return BmsBq76940Bridge_Init(); }
static bool BmsAfeBq76940_Wake(void) { return BmsBq76940Bridge_Wake(); }
static bool BmsAfeBq76940_SetChargeEnable(bool enable) { return BmsBq76940Bridge_SetChargeEnable(enable); }
static bool BmsAfeBq76940_SetDischargeEnable(bool enable) { return BmsBq76940Bridge_SetDischargeEnable(enable); }
static bool BmsAfeBq76940_SetBalanceMask(uint32_t balance_mask) { return BmsBq76940Bridge_SetBalanceMask(balance_mask); }
static bool BmsAfeBq76940_EnterIdle(void) { return BmsBq76940Bridge_EnterIdle(); }
static bool BmsAfeBq76940_EnterSleep(void) { return BmsBq76940Bridge_EnterSleep(); }
static bool BmsAfeBq76940_EnterShip(void) { return BmsBq76940Bridge_EnterShip(); }
static bool BmsAfeBq76940_ClearFaults(void) { return BmsBq76940Bridge_ClearFaults(); }

static bool BmsAfeBq76940_Sample(BmsSampleData *sample, BmsFaultBits *faults)
{
    uint8_t i;
    BmsBq76940BridgeSample bridge_sample;
    BmsBq76940BridgeFaults bridge_faults;

    if ((sample == 0) || (faults == 0))
    {
        return false;
    }

    memset(&bridge_sample, 0, sizeof(bridge_sample));
    memset(&bridge_faults, 0, sizeof(bridge_faults));
    if (!BmsBq76940Bridge_Sample(&bridge_sample, &bridge_faults))
    {
        return false;
    }

    memset(sample, 0, sizeof(*sample));
    sample->cell_count = bridge_sample.cell_count;
    sample->temp_count = bridge_sample.temp_count;
    sample->current_ma = bridge_sample.current_ma;
    sample->pack_mv = bridge_sample.pack_mv;
    sample->charger_present = bridge_sample.charger_present;
    sample->load_present = bridge_sample.load_present;
    sample->valid = true;

    for (i = 0U; (i < bridge_sample.cell_count) && (i < BMS_MAX_CELLS); ++i)
    {
        sample->cell_mv[i] = bridge_sample.cell_mv[i];
    }

    for (i = 0U; (i < bridge_sample.temp_count) && (i < BMS_MAX_TEMPS); ++i)
    {
        sample->temp_dC[i] = bridge_sample.temp_dC[i];
    }

    faults->cell_ov = bridge_faults.cell_ov;
    faults->cell_uv = bridge_faults.cell_uv;
    faults->chg_oc = bridge_faults.chg_oc;
    faults->dsg_oc = bridge_faults.dsg_oc;
    faults->short_circuit = bridge_faults.short_circuit;
    faults->chg_ot = bridge_faults.chg_ot;
    faults->chg_ut = bridge_faults.chg_ut;
    faults->dsg_ot = bridge_faults.dsg_ot;
    faults->dsg_ut = bridge_faults.dsg_ut;
    faults->sensor_fault = bridge_faults.sensor_fault;
    return true;
}

static const BmsAfeOps g_bms_afe_bq76940_ops = {
    BmsAfeBq76940_Init,
    BmsAfeBq76940_Wake,
    BmsAfeBq76940_Sample,
    BmsAfeBq76940_SetChargeEnable,
    BmsAfeBq76940_SetDischargeEnable,
    BmsAfeBq76940_SetBalanceMask,
    BmsAfeBq76940_EnterIdle,
    BmsAfeBq76940_EnterSleep,
    BmsAfeBq76940_EnterShip,
    BmsAfeBq76940_ClearFaults
};

void BmsAfe_RegisterBq76940(void)
{
    (void)BmsAfe_Register(BMS_AFE_BQ76940, &g_bms_afe_bq76940_ops);
}
