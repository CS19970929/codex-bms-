#ifndef BMS_ALGO_H
#define BMS_ALGO_H

#include "bms_types.h"

void BmsAlgo_RefreshDerivedData(BmsSampleData *sample);
void BmsAlgo_EvaluateProtection(BmsContext *ctx, const BmsConfig *cfg);
void BmsAlgo_UpdateRunState(BmsContext *ctx);
void BmsAlgo_UpdateSoc(BmsContext *ctx, const BmsConfig *cfg, uint16_t period_ms);
void BmsAlgo_UpdateSoh(BmsContext *ctx, const BmsConfig *cfg);
uint32_t BmsAlgo_BuildBalanceMask(BmsContext *ctx, const BmsConfig *cfg);
BmsPowerState BmsAlgo_DecidePowerState(BmsContext *ctx, const BmsConfig *cfg);

#endif
