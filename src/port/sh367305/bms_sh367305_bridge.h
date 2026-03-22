#ifndef BMS_SH367305_BRIDGE_H
#define BMS_SH367305_BRIDGE_H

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
} BmsSh367305BridgeSample;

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
} BmsSh367305BridgeFaults;

bool BmsSh367305Bridge_Init(void);
bool BmsSh367305Bridge_Wake(void);
bool BmsSh367305Bridge_Sample(BmsSh367305BridgeSample *sample, BmsSh367305BridgeFaults *faults);
bool BmsSh367305Bridge_SetChargeEnable(bool enable);
bool BmsSh367305Bridge_SetDischargeEnable(bool enable);
bool BmsSh367305Bridge_SetBalanceMask(uint32_t balance_mask);
bool BmsSh367305Bridge_EnterIdle(void);
bool BmsSh367305Bridge_EnterSleep(void);
bool BmsSh367305Bridge_EnterShip(void);
bool BmsSh367305Bridge_ClearFaults(void);

#endif
