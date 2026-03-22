#ifndef BMS_COMM_H
#define BMS_COMM_H

#include "bms_types.h"

void BmsComm_Init(BmsContext *ctx, BmsConfig *cfg);
void BmsComm_Poll(void);

#endif
