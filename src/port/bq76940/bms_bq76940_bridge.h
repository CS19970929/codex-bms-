#ifndef BMS_BQ76940_BRIDGE_H
#define BMS_BQ76940_BRIDGE_H

#include "bms_types.h"

typedef struct
{
    uint8_t cell_count;
    uint8_t temp_count;
    uint16_t cell_mv[BMS_MAX_CELLS];
    int16_t temp_dC[BMS_MAX_TEMPS];
    int32_t current_ma;
    uint32_t pack_mv;
    bool charger_present;
    bool load_present;
} BmsBq76940BridgeSample;

typedef struct
{
    bool cell_ov;
    bool cell_uv;
    bool chg_oc;
    bool dsg_oc;
    bool short_circuit;
    bool chg_ot;
    bool chg_ut;
    bool dsg_ot;
    bool dsg_ut;
    bool sensor_fault;
} BmsBq76940BridgeFaults;

bool BmsBq76940Bridge_Init(void);
bool BmsBq76940Bridge_Wake(void);
bool BmsBq76940Bridge_Sample(BmsBq76940BridgeSample *sample, BmsBq76940BridgeFaults *faults);
bool BmsBq76940Bridge_SetChargeEnable(bool enable);
bool BmsBq76940Bridge_SetDischargeEnable(bool enable);
bool BmsBq76940Bridge_SetBalanceMask(uint32_t balance_mask);
bool BmsBq76940Bridge_EnterIdle(void);
bool BmsBq76940Bridge_EnterSleep(void);
bool BmsBq76940Bridge_EnterShip(void);
bool BmsBq76940Bridge_ClearFaults(void);

#endif
