#ifndef BMS_EVENT_LOG_H
#define BMS_EVENT_LOG_H

#include "bms_board.h"
#include "bms_types.h"

#define BMS_EVENT_LOG_CAPACITY 32U

typedef enum
{
    BMS_EVENT_NONE = 0,
    BMS_EVENT_BOOT,
    BMS_EVENT_AFE_COMM_LOST,
    BMS_EVENT_CELL_OV,
    BMS_EVENT_CELL_UV,
    BMS_EVENT_CHG_OC,
    BMS_EVENT_DSG_OC,
    BMS_EVENT_SHORT_CIRCUIT,
    BMS_EVENT_CHG_OT,
    BMS_EVENT_CHG_UT,
    BMS_EVENT_DSG_OT,
    BMS_EVENT_DSG_UT,
    BMS_EVENT_SENSOR_FAULT,
    BMS_EVENT_POWER_STATE_CHANGE,
    BMS_EVENT_BALANCE_STATE_CHANGE,
    BMS_EVENT_WAKEUP,
    BMS_EVENT_SHIP_ENTER
} BmsEventCode;

typedef struct
{
    uint32_t uptime_s;
    BmsEventCode code;
    uint16_t detail;
    uint32_t value;
} BmsEventRecord;

typedef struct
{
    uint16_t write_index;
    uint16_t count;
    BmsEventRecord records[BMS_EVENT_LOG_CAPACITY];
} BmsEventLogImage;

void BmsEventLog_Init(void);
void BmsEventLog_Push(uint32_t uptime_s, BmsEventCode code, uint16_t detail, uint32_t value);
void BmsEventLog_CaptureFaultTransitions(const BmsContext *ctx);
void BmsEventLog_CaptureStateTransitions(const BmsContext *ctx);
void BmsEventLog_PushWakeup(uint32_t uptime_s, BmsPowerState previous_state, BmsBoardWakeSource source);
void BmsEventLog_PushShipEnter(uint32_t uptime_s, BmsPowerState previous_state);
uint16_t BmsEventLog_GetCount(void);
bool BmsEventLog_GetLatest(uint16_t index_from_latest, BmsEventRecord *record);
void BmsEventLog_Export(BmsEventLogImage *image);
void BmsEventLog_Import(const BmsEventLogImage *image);

#endif
