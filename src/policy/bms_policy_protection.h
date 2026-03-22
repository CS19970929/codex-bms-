#ifndef BMS_POLICY_PROTECTION_H
#define BMS_POLICY_PROTECTION_H

#include "bms_types.h"

void BmsPolicyProtection_Run(BmsContext *ctx, const BmsConfig *cfg, uint16_t period_ms);
BmsFaultLevel BmsPolicyProtection_Classify(const BmsContext *ctx);

#endif
