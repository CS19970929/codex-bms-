#ifndef BMS_POLICY_POWER_H
#define BMS_POLICY_POWER_H

#include "bms_types.h"

BmsPowerState BmsPolicyPower_Decide(BmsContext *ctx, const BmsConfig *cfg);

#endif
