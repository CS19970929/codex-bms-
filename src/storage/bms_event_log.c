#include "bms_event_log.h"

#include <string.h>

typedef struct
{
    bool afe_comm_lost;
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
    BmsPowerState power_state;
    uint32_t balance_mask;
} BmsEventShadow;

static BmsEventRecord g_event_log[BMS_EVENT_LOG_CAPACITY];
static uint16_t g_event_log_wr;
static uint16_t g_event_log_count;
static BmsEventShadow g_event_shadow;

void BmsEventLog_Init(void)
{
    memset(g_event_log, 0, sizeof(g_event_log));
    memset(&g_event_shadow, 0, sizeof(g_event_shadow));
    g_event_shadow.power_state = BMS_POWER_ACTIVE;
    g_event_log_wr = 0U;
    g_event_log_count = 0U;
}

void BmsEventLog_Push(uint32_t uptime_s, BmsEventCode code, uint16_t detail, uint32_t value)
{
    BmsEventRecord *record = &g_event_log[g_event_log_wr];

    record->uptime_s = uptime_s;
    record->code = code;
    record->detail = detail;
    record->value = value;

    g_event_log_wr = (uint16_t)((g_event_log_wr + 1U) % BMS_EVENT_LOG_CAPACITY);
    if (g_event_log_count < BMS_EVENT_LOG_CAPACITY)
    {
        g_event_log_count++;
    }
}

static void BmsEventLog_CaptureFlag(uint32_t uptime_s,
                                    bool current,
                                    bool *shadow,
                                    BmsEventCode code,
                                    uint16_t detail)
{
    if ((shadow == 0) || (*shadow == current))
    {
        return;
    }

    *shadow = current;
    BmsEventLog_Push(uptime_s, code, detail, current ? 1U : 0U);
}

void BmsEventLog_CaptureFaultTransitions(const BmsContext *ctx)
{
    if (ctx == 0)
    {
        return;
    }

    BmsEventLog_CaptureFlag(ctx->uptime_s, ctx->faults.afe_comm_lost, &g_event_shadow.afe_comm_lost, BMS_EVENT_AFE_COMM_LOST, 0U);
    BmsEventLog_CaptureFlag(ctx->uptime_s, ctx->faults.cell_ov, &g_event_shadow.cell_ov, BMS_EVENT_CELL_OV, ctx->sample.cell_max_mv);
    BmsEventLog_CaptureFlag(ctx->uptime_s, ctx->faults.cell_uv, &g_event_shadow.cell_uv, BMS_EVENT_CELL_UV, ctx->sample.cell_min_mv);
    BmsEventLog_CaptureFlag(ctx->uptime_s, ctx->faults.chg_oc, &g_event_shadow.chg_oc, BMS_EVENT_CHG_OC, (uint16_t)ctx->sample.current_ma);
    BmsEventLog_CaptureFlag(ctx->uptime_s, ctx->faults.dsg_oc, &g_event_shadow.dsg_oc, BMS_EVENT_DSG_OC, (uint16_t)(-ctx->sample.current_ma));
    BmsEventLog_CaptureFlag(ctx->uptime_s, ctx->faults.short_circuit, &g_event_shadow.short_circuit, BMS_EVENT_SHORT_CIRCUIT, 0U);
    BmsEventLog_CaptureFlag(ctx->uptime_s, ctx->faults.chg_ot, &g_event_shadow.chg_ot, BMS_EVENT_CHG_OT, (uint16_t)ctx->sample.temp_dC[0]);
    BmsEventLog_CaptureFlag(ctx->uptime_s, ctx->faults.chg_ut, &g_event_shadow.chg_ut, BMS_EVENT_CHG_UT, (uint16_t)ctx->sample.temp_dC[0]);
    BmsEventLog_CaptureFlag(ctx->uptime_s, ctx->faults.dsg_ot, &g_event_shadow.dsg_ot, BMS_EVENT_DSG_OT, (uint16_t)ctx->sample.temp_dC[0]);
    BmsEventLog_CaptureFlag(ctx->uptime_s, ctx->faults.dsg_ut, &g_event_shadow.dsg_ut, BMS_EVENT_DSG_UT, (uint16_t)ctx->sample.temp_dC[0]);
    BmsEventLog_CaptureFlag(ctx->uptime_s, ctx->faults.sensor_fault, &g_event_shadow.sensor_fault, BMS_EVENT_SENSOR_FAULT, 0U);
}

void BmsEventLog_CaptureStateTransitions(const BmsContext *ctx)
{
    if (ctx == 0)
    {
        return;
    }

    if (g_event_shadow.power_state != ctx->power_state)
    {
        g_event_shadow.power_state = ctx->power_state;
        BmsEventLog_Push(ctx->uptime_s, BMS_EVENT_POWER_STATE_CHANGE, (uint16_t)ctx->power_state, ctx->actuator.balance_mask);
    }

    if (g_event_shadow.balance_mask != ctx->actuator.balance_mask)
    {
        g_event_shadow.balance_mask = ctx->actuator.balance_mask;
        BmsEventLog_Push(ctx->uptime_s, BMS_EVENT_BALANCE_STATE_CHANGE, 0U, ctx->actuator.balance_mask);
    }
}

void BmsEventLog_PushWakeup(uint32_t uptime_s, BmsPowerState previous_state, BmsBoardWakeSource source)
{
    BmsEventLog_Push(uptime_s, BMS_EVENT_WAKEUP, (uint16_t)previous_state, (uint32_t)source);
}

void BmsEventLog_PushShipEnter(uint32_t uptime_s, BmsPowerState previous_state)
{
    BmsEventLog_Push(uptime_s, BMS_EVENT_SHIP_ENTER, (uint16_t)previous_state, 0U);
}

uint16_t BmsEventLog_GetCount(void)
{
    return g_event_log_count;
}

bool BmsEventLog_GetLatest(uint16_t index_from_latest, BmsEventRecord *record)
{
    uint16_t idx;

    if ((record == 0) || (index_from_latest >= g_event_log_count))
    {
        return false;
    }

    idx = (uint16_t)((g_event_log_wr + BMS_EVENT_LOG_CAPACITY - 1U - index_from_latest) % BMS_EVENT_LOG_CAPACITY);
    *record = g_event_log[idx];
    return true;
}

void BmsEventLog_Export(BmsEventLogImage *image)
{
    if (image == 0)
    {
        return;
    }

    image->write_index = g_event_log_wr;
    image->count = g_event_log_count;
    memcpy(image->records, g_event_log, sizeof(g_event_log));
}

void BmsEventLog_Import(const BmsEventLogImage *image)
{
    if (image == 0)
    {
        return;
    }

    memset(g_event_log, 0, sizeof(g_event_log));
    memcpy(g_event_log, image->records, sizeof(g_event_log));
    g_event_log_wr = (image->write_index < BMS_EVENT_LOG_CAPACITY) ? image->write_index : 0U;
    g_event_log_count = (image->count <= BMS_EVENT_LOG_CAPACITY) ? image->count : BMS_EVENT_LOG_CAPACITY;
}
