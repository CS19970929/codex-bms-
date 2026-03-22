#include "bms_afe.h"

void BmsAfe_RegisterSh367305(void);
void BmsAfe_RegisterSh367309(void);
void BmsAfe_RegisterSh3673520(void);
void BmsAfe_RegisterBq76940(void);

static const BmsAfeOps *g_bms_afe_registry[BMS_AFE_BQ76940 + 1];
static const BmsAfeOps *g_bms_afe_active_ops;

bool BmsAfe_Register(BmsAfeType type, const BmsAfeOps *ops)
{
    if ((type == BMS_AFE_NONE) || (type > BMS_AFE_BQ76940) || (ops == 0))
    {
        return false;
    }

    g_bms_afe_registry[type] = ops;
    return true;
}

bool BmsAfe_Select(BmsAfeType type)
{
    if ((type == BMS_AFE_NONE) || (type > BMS_AFE_BQ76940))
    {
        return false;
    }

    g_bms_afe_active_ops = g_bms_afe_registry[type];
    return (g_bms_afe_active_ops != 0);
}

bool BmsAfe_Init(void)
{
    return (g_bms_afe_active_ops != 0) && g_bms_afe_active_ops->init && g_bms_afe_active_ops->init();
}

bool BmsAfe_Wake(void)
{
    return (g_bms_afe_active_ops != 0) && g_bms_afe_active_ops->wake && g_bms_afe_active_ops->wake();
}

bool BmsAfe_Sample(BmsSampleData *sample, BmsFaultBits *faults)
{
    return (g_bms_afe_active_ops != 0) && g_bms_afe_active_ops->sample &&
           g_bms_afe_active_ops->sample(sample, faults);
}

bool BmsAfe_SetChargeEnable(bool enable)
{
    return (g_bms_afe_active_ops != 0) && g_bms_afe_active_ops->set_charge_enable &&
           g_bms_afe_active_ops->set_charge_enable(enable);
}

bool BmsAfe_SetDischargeEnable(bool enable)
{
    return (g_bms_afe_active_ops != 0) && g_bms_afe_active_ops->set_discharge_enable &&
           g_bms_afe_active_ops->set_discharge_enable(enable);
}

bool BmsAfe_SetBalanceMask(uint32_t balance_mask)
{
    return (g_bms_afe_active_ops != 0) && g_bms_afe_active_ops->set_balance_mask &&
           g_bms_afe_active_ops->set_balance_mask(balance_mask);
}

bool BmsAfe_EnterIdle(void)
{
    return (g_bms_afe_active_ops != 0) && g_bms_afe_active_ops->enter_idle &&
           g_bms_afe_active_ops->enter_idle();
}

bool BmsAfe_EnterSleep(void)
{
    return (g_bms_afe_active_ops != 0) && g_bms_afe_active_ops->enter_sleep &&
           g_bms_afe_active_ops->enter_sleep();
}

bool BmsAfe_EnterShip(void)
{
    return (g_bms_afe_active_ops != 0) && g_bms_afe_active_ops->enter_ship &&
           g_bms_afe_active_ops->enter_ship();
}

bool BmsAfe_ClearFaults(void)
{
    return (g_bms_afe_active_ops != 0) && g_bms_afe_active_ops->clear_faults &&
           g_bms_afe_active_ops->clear_faults();
}

void BmsAfe_RegisterBuiltinDrivers(void)
{
    BmsAfe_RegisterSh367305();
    BmsAfe_RegisterSh367309();
    BmsAfe_RegisterSh3673520();
    BmsAfe_RegisterBq76940();
}
