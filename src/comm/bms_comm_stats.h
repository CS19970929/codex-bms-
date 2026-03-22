#ifndef BMS_COMM_STATS_H
#define BMS_COMM_STATS_H

#include <stdint.h>

typedef struct
{
    uint32_t rx_bytes;
    uint32_t rx_frames_ok;
    uint32_t rx_frames_drop;
    uint32_t rx_unknown_proto;
    uint32_t tx_frames;
    uint32_t tx_bytes;
} BmsCommStats;

const BmsCommStats *BmsComm_GetStats(void);
void BmsComm_ResetStats(void);

#endif
