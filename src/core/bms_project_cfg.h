#ifndef BMS_PROJECT_CFG_H
#define BMS_PROJECT_CFG_H

#include "bms_types.h"

/*
 * Project-level selection switch.
 * For a real project, set this once and keep upper layers unchanged.
 */
#ifndef BMS_PROJECT_DEFAULT_AFE
#define BMS_PROJECT_DEFAULT_AFE BMS_AFE_SH367309
#endif

#endif
