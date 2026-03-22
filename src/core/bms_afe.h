#ifndef BMS_AFE_H
#define BMS_AFE_H

#include "bms_types.h"

typedef struct
{
    bool (*init)(void);
    bool (*wake)(void);
    bool (*sample)(BmsSampleData *sample, BmsFaultBits *faults);
    bool (*set_charge_enable)(bool enable);
    bool (*set_discharge_enable)(bool enable);
    bool (*set_balance_mask)(uint32_t balance_mask);
    bool (*enter_idle)(void);
    bool (*enter_sleep)(void);
    bool (*enter_ship)(void);
    bool (*clear_faults)(void);
} BmsAfeOps;

bool BmsAfe_Register(BmsAfeType type, const BmsAfeOps *ops);
bool BmsAfe_Select(BmsAfeType type);
bool BmsAfe_Init(void);
bool BmsAfe_Wake(void);
bool BmsAfe_Sample(BmsSampleData *sample, BmsFaultBits *faults);
bool BmsAfe_SetChargeEnable(bool enable);
bool BmsAfe_SetDischargeEnable(bool enable);
bool BmsAfe_SetBalanceMask(uint32_t balance_mask);
bool BmsAfe_EnterIdle(void);
bool BmsAfe_EnterSleep(void);
bool BmsAfe_EnterShip(void);
bool BmsAfe_ClearFaults(void);

void BmsAfe_RegisterBuiltinDrivers(void);

#endif
