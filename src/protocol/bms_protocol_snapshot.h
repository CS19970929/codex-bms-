#ifndef BMS_PROTOCOL_SNAPSHOT_H
#define BMS_PROTOCOL_SNAPSHOT_H

#include "bms_types.h"

typedef struct
{
    uint16_t pack_voltage_10mv;
    uint16_t current_100ma;
    uint16_t temp_max_dC;
    uint16_t soc_percent;
    uint16_t soh_percent;
    uint16_t cell_max_mv;
    uint16_t cell_min_mv;
    uint16_t cell_delta_mv;
    uint16_t balance_mask_lsw;
    uint16_t fault_word0;
    uint16_t fault_level;
    uint16_t run_state;
    uint16_t power_state;
    uint16_t cell_count;
    uint16_t temp_count;
} BmsProtocolSnapshot;

void BmsProtocol_BuildSnapshot(const BmsContext *ctx, BmsProtocolSnapshot *snapshot);

#endif
