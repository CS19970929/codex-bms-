#include "bms_afe.h"
#include "bms_sh367305_bridge.h"

#include <string.h>

static bool BmsAfeSh367305_Init(void) { return BmsSh367305Bridge_Init(); }
static bool BmsAfeSh367305_Wake(void) { return BmsSh367305Bridge_Wake(); }
static bool BmsAfeSh367305_SetChargeEnable(bool enable) { return BmsSh367305Bridge_SetChargeEnable(enable); }
static bool BmsAfeSh367305_SetDischargeEnable(bool enable) { return BmsSh367305Bridge_SetDischargeEnable(enable); }
static bool BmsAfeSh367305_SetBalanceMask(uint32_t balance_mask) { return BmsSh367305Bridge_SetBalanceMask(balance_mask); }
static bool BmsAfeSh367305_EnterIdle(void) { return BmsSh367305Bridge_EnterIdle(); }
static bool BmsAfeSh367305_EnterSleep(void) { return BmsSh367305Bridge_EnterSleep(); }
static bool BmsAfeSh367305_EnterShip(void) { return BmsSh367305Bridge_EnterShip(); }
static bool BmsAfeSh367305_ClearFaults(void) { return BmsSh367305Bridge_ClearFaults(); }

static bool BmsAfeSh367305_Sample(BmsSampleData *sample, BmsFaultBits *faults)
{
    uint8_t i;
    BmsSh367305BridgeSample bridge_sample;
    BmsSh367305BridgeFaults bridge_faults;

    if ((sample == 0) || (faults == 0))
    {
        return false;
    }

    memset(&bridge_sample, 0, sizeof(bridge_sample));
    memset(&bridge_faults, 0, sizeof(bridge_faults));
    if (!BmsSh367305Bridge_Sample(&bridge_sample, &bridge_faults))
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

static const BmsAfeOps g_bms_afe_sh367305_ops = {
    BmsAfeSh367305_Init,
    BmsAfeSh367305_Wake,
    BmsAfeSh367305_Sample,
    BmsAfeSh367305_SetChargeEnable,
    BmsAfeSh367305_SetDischargeEnable,
    BmsAfeSh367305_SetBalanceMask,
    BmsAfeSh367305_EnterIdle,
    BmsAfeSh367305_EnterSleep,
    BmsAfeSh367305_EnterShip,
    BmsAfeSh367305_ClearFaults
};

void BmsAfe_RegisterSh367305(void)
{
    (void)BmsAfe_Register(BMS_AFE_SH367305, &g_bms_afe_sh367305_ops);
}
