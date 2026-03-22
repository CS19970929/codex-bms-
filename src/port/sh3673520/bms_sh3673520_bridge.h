#ifndef BMS_SH3673520_BRIDGE_H
#define BMS_SH3673520_BRIDGE_H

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
} BmsSh3673520BridgeSample;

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
} BmsSh3673520BridgeFaults;

bool BmsSh3673520Bridge_Init(void);
bool BmsSh3673520Bridge_Wake(void);
bool BmsSh3673520Bridge_Sample(BmsSh3673520BridgeSample *sample, BmsSh3673520BridgeFaults *faults);
bool BmsSh3673520Bridge_SetChargeEnable(bool enable);
bool BmsSh3673520Bridge_SetDischargeEnable(bool enable);
bool BmsSh3673520Bridge_SetBalanceMask(uint32_t balance_mask);
bool BmsSh3673520Bridge_EnterIdle(void);
bool BmsSh3673520Bridge_EnterSleep(void);
bool BmsSh3673520Bridge_EnterShip(void);
bool BmsSh3673520Bridge_ClearFaults(void);

#endif
