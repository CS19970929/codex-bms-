#ifndef BMS_SH367309_BRIDGE_H
#define BMS_SH367309_BRIDGE_H

#include <stdint.h>
#include <stdbool.h>

#define BMS_SH367309_MAX_CELLS 32U
#define BMS_SH367309_MAX_TEMPS 8U

typedef struct
{
    uint8_t cell_count;
    uint8_t temp_count;
    uint16_t cell_mv[BMS_SH367309_MAX_CELLS];
    int16_t temp_dC[BMS_SH367309_MAX_TEMPS];
    int32_t current_ma;
    uint32_t pack_mv;
    bool charger_present;
    bool load_present;
} BmsSh367309BridgeSample;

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
} BmsSh367309BridgeFaults;

bool BmsSh367309Bridge_Init(void);
bool BmsSh367309Bridge_Wake(void);
bool BmsSh367309Bridge_Sample(BmsSh367309BridgeSample *sample, BmsSh367309BridgeFaults *faults);
bool BmsSh367309Bridge_SetChargeEnable(bool enable);
bool BmsSh367309Bridge_SetDischargeEnable(bool enable);
bool BmsSh367309Bridge_SetBalanceMask(uint32_t balance_mask);
bool BmsSh367309Bridge_EnterIdle(void);
bool BmsSh367309Bridge_EnterSleep(void);
bool BmsSh367309Bridge_EnterShip(void);
bool BmsSh367309Bridge_ClearFaults(void);

#endif
