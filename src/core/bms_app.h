#ifndef BMS_APP_H
#define BMS_APP_H

#include "bms_cfg.h"

void BmsApp_Init(BmsAfeType afe_type);
void BmsApp_Task10ms(void);
void BmsApp_Task100ms(void);
void BmsApp_Task500ms(void);
void BmsApp_Task1s(void);

const BmsContext *BmsApp_GetContext(void);
const BmsConfig *BmsApp_GetConfig(void);
BmsContext *BmsApp_GetContextMutable(void);
BmsConfig *BmsApp_GetConfigMutable(void);
void BmsApp_SetCommActive(bool active);
void BmsApp_ResetEventLog(void);
void BmsApp_SetSocPermille(uint16_t soc_permille);
void BmsApp_SetChargeDischargeEnable(bool chg_enable, bool dsg_enable);

#endif
