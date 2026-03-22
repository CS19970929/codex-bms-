#include "bms_board.h"
#include "bms_comm.h"
#include "bms_comm_stats.h"
#include "bms_cfg.h"
#include "bms_event_log.h"
#include "bms_nvram.h"
#include "bms_protocol_customer_frame.h"
#include "bms_nvram_flash_port.h"
#include "bms_param_profile.h"
#include "bms_protocol_sci.h"
#include "bms_protocol_sci_frame.h"
#include "bms_protocol_sci_map.h"
#include "bms_policy_balance.h"
#include "bms_policy_power.h"
#include "bms_policy_protection.h"
#include "bms_policy_soc.h"
#include "bms_policy_soh.h"
#include "bms_param_codec.h"

#include <assert.h>
#include <string.h>

static uint8_t g_test_rx_stream[128];
static uint16_t g_test_rx_len;
static uint16_t g_test_rx_rd;
static uint8_t g_test_tx_stream[128];
static uint16_t g_test_tx_len;
static BmsBoardCommStatus g_test_comm_status;
static BmsBoardWakeSource g_test_wake_source;

bool BmsBoard_CommReadByte(uint8_t *byte)
{
    if ((byte == 0) || (g_test_rx_rd >= g_test_rx_len))
    {
        return false;
    }

    *byte = g_test_rx_stream[g_test_rx_rd];
    g_test_rx_rd++;
    return true;
}

bool BmsBoard_CommWrite(const uint8_t *data, uint16_t length)
{
    if ((data == 0) || (length > sizeof(g_test_tx_stream)))
    {
        return false;
    }

    memcpy(g_test_tx_stream, data, length);
    g_test_tx_len = length;
    return true;
}

void BmsBoard_CommGetStatus(BmsBoardCommStatus *status)
{
    if (status == 0)
    {
        return;
    }

    *status = g_test_comm_status;
}

BmsBoardWakeSource BmsBoard_GetAndClearWakeSource(void)
{
    const BmsBoardWakeSource source = g_test_wake_source;
    g_test_wake_source = BMS_BOARD_WAKE_NONE;
    return source;
}

static uint16_t Test_CommCrc16Rtu(const uint8_t *data, uint16_t len)
{
    uint16_t i;
    uint16_t crc = 0xFFFFU;
    uint8_t bit;

    for (i = 0U; i < len; ++i)
    {
        crc ^= data[i];
        for (bit = 0U; bit < 8U; ++bit)
        {
            if ((crc & 0x0001U) != 0U)
            {
                crc >>= 1U;
                crc ^= 0xA001U;
            }
            else
            {
                crc >>= 1U;
            }
        }
    }

    return crc;
}

static void Test_CommLoadRx(const uint8_t *data, uint16_t len)
{
    memset(g_test_rx_stream, 0, sizeof(g_test_rx_stream));
    memcpy(g_test_rx_stream, data, len);
    g_test_rx_len = len;
    g_test_rx_rd = 0U;
    memset(g_test_tx_stream, 0, sizeof(g_test_tx_stream));
    g_test_tx_len = 0U;
    memset(&g_test_comm_status, 0, sizeof(g_test_comm_status));
    g_test_wake_source = BMS_BOARD_WAKE_NONE;
}

static void Test_ProtectionShouldTripCellOv(void)
{
    BmsContext ctx;
    BmsConfig cfg = BMS_DEFAULT_CONFIG;

    memset(&ctx, 0, sizeof(ctx));
    ctx.sample.valid = true;
    ctx.sample.cell_count = 16U;
    ctx.sample.temp_count = 2U;
    ctx.sample.cell_max_mv = 4250U;
    ctx.sample.cell_min_mv = 3500U;
    ctx.sample.temp_dC[0] = 250;
    ctx.sample.temp_dC[1] = 260;

    BmsPolicyProtection_Run(&ctx, &cfg, 100U);
    BmsPolicyProtection_Run(&ctx, &cfg, 100U);
    BmsPolicyProtection_Run(&ctx, &cfg, 100U);

    assert(ctx.faults.cell_ov);
    assert(!ctx.actuator.chg_enable);
}

static void Test_BalanceShouldEnableOnRest(void)
{
    BmsContext ctx;
    BmsConfig cfg = BMS_DEFAULT_CONFIG;
    uint32_t mask;

    memset(&ctx, 0, sizeof(ctx));
    ctx.balance_allowed = true;
    ctx.power_state = BMS_POWER_ACTIVE;
    ctx.sample.valid = true;
    ctx.sample.cell_count = 4U;
    ctx.sample.pack_mv = 14020U;
    ctx.sample.cell_min_mv = 3490U;
    ctx.sample.cell_delta_mv = 30U;
    ctx.sample.cell_mv[0] = 3520U;
    ctx.sample.cell_mv[1] = 3490U;
    ctx.sample.cell_mv[2] = 3500U;
    ctx.sample.cell_mv[3] = 3510U;
    ctx.estimator.rest_seconds = cfg.balance_min_rest_s;

    mask = BmsPolicyBalance_BuildMask(&ctx, &cfg, 500U);
    assert(mask != 0U);
}

static void Test_SocSohShouldConverge(void)
{
    BmsContext ctx;
    BmsConfig cfg = BMS_DEFAULT_CONFIG;

    memset(&ctx, 0, sizeof(ctx));
    ctx.sample.valid = true;
    ctx.sample.cell_count = 16U;
    ctx.sample.temp_count = 2U;
    ctx.estimator.learned_capacity_mah = cfg.nominal_capacity_mah;
    ctx.sample.cell_max_mv = cfg.soc_full_anchor_mv;
    ctx.sample.cell_min_mv = cfg.soc_full_anchor_mv;
    ctx.sample.charger_present = true;
    BmsPolicySoc_Update(&ctx, &cfg, 500U);
    assert(ctx.estimator.soc_permille == 1000U);

    ctx.sample.charger_present = false;
    ctx.sample.current_ma = -300;
    ctx.sample.cell_max_mv = (uint16_t)(cfg.soc_empty_anchor_mv + 20U);
    ctx.sample.cell_min_mv = cfg.soc_empty_anchor_mv;
    BmsPolicySoc_Update(&ctx, &cfg, 500U);
    assert(ctx.estimator.soc_permille == 0U);

    ctx.estimator.full_anchor_seen = true;
    ctx.estimator.empty_anchor_seen = true;
    ctx.estimator.discharge_mah_x100_since_full = cfg.nominal_capacity_mah * 100U;
    BmsPolicySoh_Update(&ctx, &cfg);
    assert(ctx.estimator.soh_permille > 0U);
}

static void Test_PowerShouldStayActiveWhenCharging(void)
{
    BmsContext ctx;
    BmsConfig cfg = BMS_DEFAULT_CONFIG;

    memset(&ctx, 0, sizeof(ctx));
    ctx.sample.charger_present = true;
    assert(BmsPolicyPower_Decide(&ctx, &cfg) == BMS_POWER_ACTIVE);
}

static void Test_PowerShouldEnterIdleAndSleepWhenQuiet(void)
{
    BmsContext ctx;
    BmsConfig cfg = BMS_DEFAULT_CONFIG;
    uint16_t i;

    memset(&ctx, 0, sizeof(ctx));
    ctx.sample.valid = true;
    ctx.run_state = BMS_RUN_STANDBY;

    for (i = 0U; i < cfg.idle_entry_delay_s * 10U; ++i)
    {
        (void)BmsPolicyPower_Decide(&ctx, &cfg);
    }
    assert(BmsPolicyPower_Decide(&ctx, &cfg) == BMS_POWER_IDLE);

    memset(&ctx, 0, sizeof(ctx));
    ctx.sample.valid = true;
    ctx.run_state = BMS_RUN_STANDBY;
    for (i = 0U; i < cfg.sleep_entry_delay_s * 10U; ++i)
    {
        (void)BmsPolicyPower_Decide(&ctx, &cfg);
    }
    assert(BmsPolicyPower_Decide(&ctx, &cfg) == BMS_POWER_SLEEP);
}

static void Test_PowerShouldStayActiveOnProtectFault(void)
{
    BmsContext ctx;
    BmsConfig cfg = BMS_DEFAULT_CONFIG;

    memset(&ctx, 0, sizeof(ctx));
    ctx.sample.valid = true;
    ctx.run_state = BMS_RUN_STANDBY;
    ctx.fault_level = BMS_FAULT_LEVEL_PROTECT;
    assert(BmsPolicyPower_Decide(&ctx, &cfg) == BMS_POWER_ACTIVE);
}

static void Test_PowerShouldStayActiveWhenCommPending(void)
{
    BmsContext ctx;
    BmsConfig cfg = BMS_DEFAULT_CONFIG;

    memset(&ctx, 0, sizeof(ctx));
    ctx.sample.valid = true;
    ctx.run_state = BMS_RUN_STANDBY;
    ctx.comm_active = true;
    assert(BmsPolicyPower_Decide(&ctx, &cfg) == BMS_POWER_ACTIVE);
}

static void Test_NvramShouldRoundTrip(void)
{
    BmsConfig cfg = BMS_DEFAULT_CONFIG;
    BmsEstimator estimator;
    BmsConfig loaded_cfg;
    BmsEstimator loaded_estimator;

    memset(&estimator, 0, sizeof(estimator));
    memset(&loaded_cfg, 0, sizeof(loaded_cfg));
    memset(&loaded_estimator, 0, sizeof(loaded_estimator));

    estimator.soc_permille = 678U;
    estimator.soh_permille = 912U;
    estimator.learned_capacity_mah = 88888U;

    assert(BmsNvram_Save(&cfg, &estimator));
    assert(BmsNvram_Load(&loaded_cfg, &loaded_estimator));
    assert(loaded_cfg.nominal_capacity_mah == cfg.nominal_capacity_mah);
    assert(loaded_estimator.soc_permille == estimator.soc_permille);
    assert(loaded_estimator.learned_capacity_mah == estimator.learned_capacity_mah);

    estimator.soc_permille = 345U;
    assert(BmsNvram_Save(&cfg, &estimator));
    memset(&loaded_estimator, 0, sizeof(loaded_estimator));
    assert(BmsNvram_Load(&loaded_cfg, &loaded_estimator));
    assert(loaded_estimator.soc_permille == 345U);
}

static void Test_NvramShouldDeferSave(void)
{
    BmsConfig cfg = BMS_DEFAULT_CONFIG;
    BmsEstimator estimator;
    BmsConfig loaded_cfg;
    BmsEstimator loaded_estimator;

    memset(&estimator, 0, sizeof(estimator));
    memset(&loaded_cfg, 0, sizeof(loaded_cfg));
    memset(&loaded_estimator, 0, sizeof(loaded_estimator));

    BmsNvram_InitRuntime();
    estimator.soc_permille = 111U;
    assert(BmsNvram_Save(&cfg, &estimator));

    estimator.soc_permille = 222U;
    BmsNvram_RequestDeferredSave();
    assert(!BmsNvram_ServiceDeferred(&cfg, &estimator, 1000U));
    assert(BmsNvram_Load(&loaded_cfg, &loaded_estimator));
    assert(loaded_estimator.soc_permille == 111U);

    assert(BmsNvram_ServiceDeferred(&cfg, &estimator, 4000U));
    assert(BmsNvram_Load(&loaded_cfg, &loaded_estimator));
    assert(loaded_estimator.soc_permille == 222U);
}

static void Test_EventLogShouldCaptureTransitions(void)
{
    BmsContext ctx;
    BmsEventRecord record;
    BmsEventLogImage image;

    memset(&ctx, 0, sizeof(ctx));
    BmsEventLog_Init();

    ctx.uptime_s = 12U;
    ctx.faults.cell_ov = true;
    ctx.sample.cell_max_mv = 4250U;
    BmsEventLog_CaptureFaultTransitions(&ctx);
    assert(BmsEventLog_GetCount() == 1U);
    assert(BmsEventLog_GetLatest(0U, &record));
    assert(record.code == BMS_EVENT_CELL_OV);

    ctx.power_state = BMS_POWER_SLEEP;
    ctx.actuator.balance_mask = 0x0003U;
    BmsEventLog_CaptureStateTransitions(&ctx);
    assert(BmsEventLog_GetLatest(0U, &record));
    assert(record.code == BMS_EVENT_BALANCE_STATE_CHANGE);
    assert(BmsEventLog_GetLatest(1U, &record));
    assert(record.code == BMS_EVENT_POWER_STATE_CHANGE);

    memset(&image, 0, sizeof(image));
    BmsEventLog_Export(&image);
    BmsEventLog_Init();
    assert(BmsEventLog_GetCount() == 0U);
    BmsEventLog_Import(&image);
    assert(BmsEventLog_GetCount() >= 2U);

    BmsEventLog_PushWakeup(ctx.uptime_s, BMS_POWER_SLEEP, BMS_BOARD_WAKE_COMM);
    assert(BmsEventLog_GetLatest(0U, &record));
    assert(record.code == BMS_EVENT_WAKEUP);
    assert(record.detail == BMS_POWER_SLEEP);
    assert(record.value == BMS_BOARD_WAKE_COMM);

    BmsEventLog_PushShipEnter(ctx.uptime_s, BMS_POWER_ACTIVE);
    assert(BmsEventLog_GetLatest(0U, &record));
    assert(record.code == BMS_EVENT_SHIP_ENTER);
    assert(record.detail == BMS_POWER_ACTIVE);
}

static void Test_ParamProfileShouldProvideVariants(void)
{
    const BmsParamProfile *default_profile = BmsParamProfile_GetDefault();
    const BmsParamProfile *ncm_profile = BmsParamProfile_Get(BMS_PROFILE_NCM_13S_20AH);

    assert(default_profile != 0);
    assert(default_profile->series_cells == 16U);
    assert(default_profile->config.nominal_capacity_mah == 100000U);

    assert(ncm_profile != 0);
    assert(ncm_profile->chemistry == BMS_CHEM_NCM);
    assert(ncm_profile->config.cell_ov_th_mv == 4250U);
    assert(default_profile->config.sleep_poll_interval_ms == 5000U);
    assert(default_profile->config.sleep_wake_window_ms == 1500U);
}

static void Test_ParamCodecShouldRoundTripSleepStrategy(void)
{
    BmsConfig cfg = BMS_DEFAULT_CONFIG;
    uint16_t page[BMS_PARAM_OTHER_WORDS];
    const uint16_t values[] = { 4200U, 1300U };
    const uint16_t invalid_values[] = { 300U, 500U };

    memset(page, 0, sizeof(page));
    BmsParam_EncodeOther(&cfg, page, BMS_PARAM_OTHER_WORDS);
    assert(page[12] == 5000U);
    assert(page[13] == 1500U);

    assert(BmsParam_DecodeOther(&cfg, 12U, values, 2U));
    assert(cfg.sleep_poll_interval_ms == 4200U);
    assert(cfg.sleep_wake_window_ms == 1300U);
    assert(!BmsParam_DecodeOther(&cfg, 12U, invalid_values, 2U));
}

static void Test_FaultSeverityShouldClassify(void)
{
    BmsContext ctx;
    BmsConfig cfg = BMS_DEFAULT_CONFIG;

    memset(&ctx, 0, sizeof(ctx));
    ctx.sample.valid = true;
    ctx.sample.cell_count = 16U;
    ctx.sample.temp_count = 2U;
    ctx.sample.cell_max_mv = 3500U;
    ctx.sample.cell_min_mv = 3400U;
    ctx.sample.temp_dC[0] = 250;
    ctx.sample.temp_dC[1] = 260;

    ctx.faults.short_circuit = true;
    BmsPolicyProtection_Run(&ctx, &cfg, 100U);
    ctx.faults.short_circuit = true;
    BmsPolicyProtection_Run(&ctx, &cfg, 100U);
    ctx.faults.short_circuit = true;
    BmsPolicyProtection_Run(&ctx, &cfg, 100U);
    assert(ctx.fault_level == BMS_FAULT_LEVEL_LATCH);
    assert(ctx.manual_recovery_required);

    memset(&ctx, 0, sizeof(ctx));
    ctx.sample.valid = false;
    ctx.faults.afe_comm_lost = true;
    BmsPolicyProtection_Run(&ctx, &cfg, 100U);
    ctx.faults.afe_comm_lost = true;
    BmsPolicyProtection_Run(&ctx, &cfg, 100U);
    ctx.faults.afe_comm_lost = true;
    BmsPolicyProtection_Run(&ctx, &cfg, 100U);
    assert(ctx.fault_level == BMS_FAULT_LEVEL_FATAL);
}

static void Test_FlashBackendShouldExposeLayout(void)
{
    const BmsNvramBackend *backend = BmsNvramFlash_GetBackend();
    const BmsNvramFlashLayout *layout = BmsNvramFlash_GetLayout();

    assert(backend != 0);
    assert(layout != 0);
    assert(layout->slot1_addr > layout->slot0_addr);
    assert(layout->page_size != 0U);
}

static void Test_SocShouldUseChemistrySpecificOcv(void)
{
    BmsContext lfp_ctx;
    BmsContext ncm_ctx;
    BmsConfig lfp_cfg = BMS_DEFAULT_CONFIG;
    BmsConfig ncm_cfg = BMS_DEFAULT_CONFIG;

    memset(&lfp_ctx, 0, sizeof(lfp_ctx));
    memset(&ncm_ctx, 0, sizeof(ncm_ctx));
    lfp_cfg.cell_ov_th_mv = 3800U;

    lfp_ctx.sample.valid = true;
    lfp_ctx.sample.cell_count = 16U;
    lfp_ctx.sample.cell_min_mv = 3400U;
    lfp_ctx.sample.cell_max_mv = 3400U;
    lfp_ctx.estimator.learned_capacity_mah = lfp_cfg.nominal_capacity_mah;
    lfp_ctx.estimator.coulomb_mah_x100 = (uint32_t)lfp_cfg.nominal_capacity_mah * 50U;
    lfp_ctx.estimator.rest_seconds = lfp_cfg.soc_ocv_rest_s;
    lfp_ctx.estimator.rest_ms = (uint32_t)lfp_cfg.soc_ocv_rest_s * 1000U;

    ncm_ctx = lfp_ctx;
    ncm_cfg.cell_ov_th_mv = 4250U;
    ncm_cfg.soc_relax_blend_permille = 800U;

    BmsPolicySoc_Update(&lfp_ctx, &lfp_cfg, 500U);
    BmsPolicySoc_Update(&ncm_ctx, &ncm_cfg, 500U);
    assert(lfp_ctx.estimator.soc_permille != ncm_ctx.estimator.soc_permille);
}

static void Test_SohShouldRejectInvalidLearningWindow(void)
{
    BmsContext ctx;
    BmsConfig cfg = BMS_DEFAULT_CONFIG;
    uint32_t previous_capacity;

    memset(&ctx, 0, sizeof(ctx));
    ctx.sample.valid = true;
    ctx.sample.temp_count = 1U;
    ctx.sample.temp_dC[0] = 600;
    ctx.sample.current_ma = -3000;
    ctx.estimator.learned_capacity_mah = cfg.nominal_capacity_mah;
    ctx.estimator.full_anchor_seen = true;
    ctx.estimator.empty_anchor_seen = true;
    ctx.estimator.discharge_mah_x100_since_full = (uint32_t)cfg.nominal_capacity_mah * 100U;
    previous_capacity = ctx.estimator.learned_capacity_mah;

    BmsPolicySoh_Update(&ctx, &cfg);
    assert(ctx.estimator.learned_capacity_mah == previous_capacity);
}

static void Test_BalanceShouldLimitParallelCells(void)
{
    BmsContext ctx;
    BmsConfig cfg = BMS_DEFAULT_CONFIG;
    uint32_t mask;

    memset(&ctx, 0, sizeof(ctx));
    ctx.balance_allowed = true;
    ctx.power_state = BMS_POWER_ACTIVE;
    ctx.sample.valid = true;
    ctx.sample.cell_count = 6U;
    ctx.sample.temp_count = 1U;
    ctx.sample.temp_dC[0] = 250;
    ctx.sample.pack_mv = 21000U;
    ctx.sample.cell_min_mv = 3450U;
    ctx.sample.cell_delta_mv = 60U;
    ctx.sample.cell_mv[0] = 3550U;
    ctx.sample.cell_mv[1] = 3540U;
    ctx.sample.cell_mv[2] = 3535U;
    ctx.sample.cell_mv[3] = 3450U;
    ctx.sample.cell_mv[4] = 3460U;
    ctx.sample.cell_mv[5] = 3465U;
    ctx.estimator.rest_seconds = cfg.balance_min_rest_s;

    mask = BmsPolicyBalance_BuildMask(&ctx, &cfg, 500U);
    assert(mask != 0U);
    assert((mask & (mask - 1U)) != 0U);
    assert((mask & (mask - 1U) & ((mask & (mask - 1U)) - 1U)) == 0U);
}

static void Test_SciShouldExposeExtendedPages(void)
{
    BmsContext ctx;
    BmsConfig cfg = BMS_DEFAULT_CONFIG;
    uint16_t buffer[8];
    BmsSciReadRequest req;

    memset(&ctx, 0, sizeof(ctx));
    memset(buffer, 0, sizeof(buffer));
    ctx.sample.valid = true;
    ctx.sample.cell_count = 16U;
    ctx.sample.temp_count = 2U;
    ctx.sample.pack_mv = 52800U;
    ctx.sample.current_ma = -500;
    ctx.estimator.soc_permille = 650U;
    ctx.estimator.soh_permille = 970U;
    ctx.sample.cell_max_mv = 3320U;
    ctx.sample.cell_min_mv = 3300U;
    ctx.sample.cell_delta_mv = 20U;
    ctx.power_state = BMS_POWER_ACTIVE;
    ctx.run_state = BMS_RUN_DISCHARGE;
    ctx.fault_level = BMS_FAULT_LEVEL_PROTECT;
    ctx.uptime_s = 1234U;
    ctx.actuator.balance_mask = 0x0003U;
    BmsEventLog_Init();
    BmsEventLog_Push(ctx.uptime_s, BMS_EVENT_BOOT, 1U, 2U);

    req.start_addr = BMS_SCI_ADDR_RO_LCD;
    req.reg_count = 4U;
    req.buffer = buffer;
    assert(BmsProtocolSci_ReadWithConfig(&ctx, &cfg, &req));
    assert(buffer[0] != 0U);

    req.start_addr = BMS_SCI_ADDR_RO_FA_RTC;
    req.reg_count = 5U;
    assert(BmsProtocolSci_ReadWithConfig(&ctx, &cfg, &req));
    assert(buffer[0] == BMS_FAULT_LEVEL_PROTECT);
    assert(buffer[4] == 1U);

    req.start_addr = BMS_SCI_ADDR_RW_CALIB;
    req.reg_count = 4U;
    assert(BmsProtocolSci_ReadWithConfig(&ctx, &cfg, &req));
    assert(buffer[0] == 1000U);
    assert(buffer[1] == 0U);
    assert(buffer[2] == 1000U);
    assert(buffer[3] == 0U);

    req.start_addr = BMS_SCI_ADDR_RW_OTHER_CANADD;
    req.reg_count = 4U;
    assert(BmsProtocolSci_ReadWithConfig(&ctx, &cfg, &req));
    assert(buffer[0] == cfg.balance_start_mv);
    assert(buffer[1] == cfg.balance_delta_mv);
    assert(buffer[2] == cfg.balance_max_on_s);
    assert(buffer[3] == cfg.balance_min_off_s);

    req.start_addr = (uint16_t)(BMS_SCI_ADDR_RW_OTHER_CANADD + BMS_SCI_CANADD_SLEEP_RES1);
    req.reg_count = 2U;
    assert(BmsProtocolSci_ReadWithConfig(&ctx, &cfg, &req));
    assert(buffer[0] == cfg.sleep_poll_interval_ms);
    assert(buffer[1] == cfg.sleep_wake_window_ms);

    req.start_addr = BMS_SCI_ADDR_EVENT_RECORD;
    req.reg_count = 4U;
    assert(BmsProtocolSci_ReadWithConfig(&ctx, &cfg, &req));
    assert(buffer[0] == BMS_EVENT_BOOT);
}

static void Test_SciShouldReportAccess(void)
{
    assert(BmsProtocolSci_GetAccess(BMS_SCI_ADDR_RW_PROTECT) == BMS_SCI_ACCESS_RW);
    assert(BmsProtocolSci_GetAccess(BMS_SCI_ADDR_RO_LCD) == BMS_SCI_ACCESS_RO);
    assert(BmsProtocolSci_GetAccess(BMS_SCI_ADDR_EVENT_RECORD) == BMS_SCI_ACCESS_RO);
    assert(BmsProtocolSci_GetAccess(0x1234U) == BMS_SCI_ACCESS_NONE);
}

static void Test_SciShouldReadIdentityBlocks(void)
{
    BmsContext ctx;
    BmsConfig cfg = BMS_DEFAULT_CONFIG;
    uint16_t buffer[8];
    BmsSciReadRequest req;

    memset(&ctx, 0, sizeof(ctx));
    memset(buffer, 0, sizeof(buffer));

    req.start_addr = BMS_SCI_ADDR_SN_SERIAL_NUM;
    req.reg_count = 4U;
    req.buffer = buffer;
    assert(BmsProtocolSci_ReadWithConfig(&ctx, &cfg, &req));
    assert(buffer[0] != 0U);
    assert(BmsProtocolSci_IsReadableRange(BMS_SCI_ADDR_SN_SERIAL_NUM, 4U));

    req.start_addr = BMS_SCI_ADDR_SN_HARDWARE_VER;
    assert(BmsProtocolSci_ReadWithConfig(&ctx, &cfg, &req));
    assert(buffer[0] != 0U);

    req.start_addr = BMS_SCI_ADDR_SN_SOFTWARE_VER;
    assert(BmsProtocolSci_ReadWithConfig(&ctx, &cfg, &req));
    assert(buffer[0] != 0U);
    assert(!BmsProtocolSci_IsReadableRange(BMS_SCI_ADDR_SN_SOFTWARE_VER, 9U));
}

static void Test_SciShouldHandleControlCommands(void)
{
    BmsContext ctx;
    BmsConfig cfg = BMS_DEFAULT_CONFIG;
    uint16_t value;
    BmsSciWriteRequest req;

    memset(&ctx, 0, sizeof(ctx));

    value = 1U;
    req.start_addr = 0xFFFDU;
    req.reg_count = 1U;
    req.buffer = &value;
    assert(BmsProtocolSci_Write(&ctx, &cfg, &req));

    value = 75U;
    req.start_addr = 0x1005U;
    assert(BmsProtocolSci_Write(&ctx, &cfg, &req));
    assert(ctx.estimator.soc_permille == 75U);

    value = 0U;
    req.start_addr = 0x1007U;
    assert(BmsProtocolSci_Write(&ctx, &cfg, &req));

    value = 0U;
    req.start_addr = 0x1101U;
    assert(BmsProtocolSci_Write(&ctx, &cfg, &req));

    assert(BmsProtocolSci_IsControlCommand(0x1000U));
    assert(BmsProtocolSci_IsControlCommand(0x1100U));
    assert(BmsProtocolSci_IsControlCommand(0xFFFDU));
}

static void Test_SciShouldWriteLowPowerParams(void)
{
    BmsContext ctx;
    BmsConfig cfg = BMS_DEFAULT_CONFIG;
    uint16_t values[2];
    BmsSciWriteRequest req;

    memset(&ctx, 0, sizeof(ctx));
    values[0] = 4500U;
    values[1] = 1200U;
    req.start_addr = (uint16_t)(BMS_SCI_ADDR_RW_OTHER + 12U);
    req.reg_count = 2U;
    req.buffer = values;
    assert(BmsProtocolSci_Write(&ctx, &cfg, &req));
    assert(cfg.sleep_poll_interval_ms == 4500U);
    assert(cfg.sleep_wake_window_ms == 1200U);

    values[0] = 400U;
    values[1] = 500U;
    assert(!BmsProtocolSci_Write(&ctx, &cfg, &req));
    assert(cfg.sleep_poll_interval_ms == 4500U);
    assert(cfg.sleep_wake_window_ms == 1200U);
}

static void Test_SciWriteShouldRequestDeferredSave(void)
{
    BmsContext ctx;
    BmsConfig cfg = BMS_DEFAULT_CONFIG;
    BmsEstimator estimator;
    BmsSciWriteRequest req;
    uint16_t value;
    BmsConfig loaded_cfg;
    BmsEstimator loaded_estimator;

    memset(&ctx, 0, sizeof(ctx));
    memset(&estimator, 0, sizeof(estimator));
    memset(&loaded_cfg, 0, sizeof(loaded_cfg));
    memset(&loaded_estimator, 0, sizeof(loaded_estimator));

    BmsNvram_InitRuntime();
    assert(BmsNvram_Save(&cfg, &estimator));

    value = 85U;
    req.start_addr = 0x1005U;
    req.reg_count = 1U;
    req.buffer = &value;
    assert(BmsProtocolSci_Write(&ctx, &cfg, &req));
    assert(!BmsNvram_ServiceDeferred(&cfg, &ctx.estimator, 1000U));
    assert(BmsNvram_Load(&loaded_cfg, &loaded_estimator));
    assert(loaded_estimator.soc_permille != 85U);

    assert(BmsNvram_ServiceDeferred(&cfg, &ctx.estimator, 4000U));
    assert(BmsNvram_Load(&loaded_cfg, &loaded_estimator));
    assert(loaded_estimator.soc_permille == 85U);
}

static void Test_CommShouldDispatchSciFrames(void)
{
    BmsContext ctx;
    BmsConfig cfg = BMS_DEFAULT_CONFIG;
    uint8_t read_frame[8];
    uint8_t write_frame[8];
    uint16_t crc;

    memset(&ctx, 0, sizeof(ctx));
    ctx.sample.valid = true;
    ctx.sample.cell_count = 16U;
    ctx.sample.temp_count = 1U;
    ctx.sample.pack_mv = 52800U;
    ctx.estimator.soc_permille = 650U;

    BmsComm_Init(&ctx, &cfg);

    read_frame[0] = BMS_SCI_FRAME_SLAVE_ADDR;
    read_frame[1] = BMS_SCI_FRAME_CMD_READ;
    read_frame[2] = 0xD0U;
    read_frame[3] = 0x00U;
    read_frame[4] = 0x00U;
    read_frame[5] = 0x02U;
    crc = Test_CommCrc16Rtu(read_frame, 6U);
    read_frame[6] = (uint8_t)(crc & 0x00FFU);
    read_frame[7] = (uint8_t)(crc >> 8);

    Test_CommLoadRx(read_frame, sizeof(read_frame));
    BmsComm_Poll();
    assert(g_test_tx_len == 9U);
    assert(g_test_tx_stream[0] == BMS_SCI_FRAME_SLAVE_ADDR);
    assert(g_test_tx_stream[1] == BMS_SCI_FRAME_CMD_READ);
    assert(g_test_tx_stream[2] == 0x04U);
    assert((((uint16_t)g_test_tx_stream[3] << 8) | g_test_tx_stream[4]) == 5280U);
    assert(ctx.comm_active);

    write_frame[0] = BMS_SCI_FRAME_SLAVE_ADDR;
    write_frame[1] = BMS_SCI_FRAME_CMD_WRITE_SINGLE;
    write_frame[2] = 0x10U;
    write_frame[3] = 0x05U;
    write_frame[4] = 0x02U;
    write_frame[5] = 0x58U;
    crc = Test_CommCrc16Rtu(write_frame, 6U);
    write_frame[6] = (uint8_t)(crc & 0x00FFU);
    write_frame[7] = (uint8_t)(crc >> 8);

    Test_CommLoadRx(write_frame, sizeof(write_frame));
    BmsComm_Poll();
    assert(g_test_tx_len == 8U);
    assert(g_test_tx_stream[0] == BMS_SCI_FRAME_SLAVE_ADDR);
    assert(g_test_tx_stream[1] == BMS_SCI_FRAME_CMD_WRITE_SINGLE);
    assert(g_test_tx_stream[2] == 0x10U);
    assert(g_test_tx_stream[3] == 0x05U);
    assert(g_test_tx_stream[4] == 0x02U);
    assert(g_test_tx_stream[5] == 0x58U);
}

static void Test_CommShouldReportSciExceptions(void)
{
    BmsContext ctx;
    BmsConfig cfg = BMS_DEFAULT_CONFIG;
    uint8_t frame[8];
    uint16_t crc;

    memset(&ctx, 0, sizeof(ctx));
    BmsComm_Init(&ctx, &cfg);

    frame[0] = BMS_SCI_FRAME_SLAVE_ADDR;
    frame[1] = BMS_SCI_FRAME_CMD_READ;
    frame[2] = 0x12U;
    frame[3] = 0x34U;
    frame[4] = 0x00U;
    frame[5] = 0x01U;
    crc = Test_CommCrc16Rtu(frame, 6U);
    frame[6] = (uint8_t)(crc & 0x00FFU);
    frame[7] = (uint8_t)(crc >> 8);
    Test_CommLoadRx(frame, 8U);
    BmsComm_Poll();
    assert(g_test_tx_len == 5U);
    assert(g_test_tx_stream[1] == (uint8_t)(BMS_SCI_FRAME_CMD_READ | 0x80U));
    assert(g_test_tx_stream[2] == BMS_SCI_FRAME_ERROR_ADDR_INVALID);

    frame[0] = BMS_SCI_FRAME_SLAVE_ADDR;
    frame[1] = BMS_SCI_FRAME_CMD_WRITE_SINGLE;
    frame[2] = 0xD0U;
    frame[3] = 0x00U;
    frame[4] = 0x00U;
    frame[5] = 0x01U;
    crc = Test_CommCrc16Rtu(frame, 6U);
    frame[6] = (uint8_t)(crc & 0x00FFU);
    frame[7] = (uint8_t)(crc >> 8);
    Test_CommLoadRx(frame, 8U);
    BmsComm_Poll();
    assert(g_test_tx_len == 5U);
    assert(g_test_tx_stream[1] == (uint8_t)(BMS_SCI_FRAME_CMD_WRITE_SINGLE | 0x80U));
    assert(g_test_tx_stream[2] == BMS_SCI_FRAME_ERROR_NO_PERMISSION);
}

static void Test_CommShouldHandleSciBroadcastWriteWithoutResponse(void)
{
    BmsContext ctx;
    BmsConfig cfg = BMS_DEFAULT_CONFIG;
    uint8_t frame[8];
    uint16_t crc;

    memset(&ctx, 0, sizeof(ctx));
    BmsComm_Init(&ctx, &cfg);

    frame[0] = BMS_SCI_FRAME_BROADCAST_ADDR;
    frame[1] = BMS_SCI_FRAME_CMD_WRITE_SINGLE;
    frame[2] = 0x10U;
    frame[3] = 0x05U;
    frame[4] = 0x02U;
    frame[5] = 0x58U;
    crc = Test_CommCrc16Rtu(frame, 6U);
    frame[6] = (uint8_t)(crc & 0x00FFU);
    frame[7] = (uint8_t)(crc >> 8);

    Test_CommLoadRx(frame, sizeof(frame));
    BmsComm_Poll();
    assert(g_test_tx_len == 0U);
}

static void Test_CommShouldValidateSciMultiWrite(void)
{
    BmsContext ctx;
    BmsConfig cfg = BMS_DEFAULT_CONFIG;
    uint8_t frame[13];
    uint16_t crc;

    memset(&ctx, 0, sizeof(ctx));
    BmsComm_Init(&ctx, &cfg);

    frame[0] = BMS_SCI_FRAME_SLAVE_ADDR;
    frame[1] = BMS_SCI_FRAME_CMD_WRITE_MULTI;
    frame[2] = 0x10U;
    frame[3] = 0x05U;
    frame[4] = 0x00U;
    frame[5] = 0x02U;
    frame[6] = 0x04U;
    frame[7] = 0x00U;
    frame[8] = 0x64U;
    frame[9] = 0x00U;
    frame[10] = 0x65U;
    crc = Test_CommCrc16Rtu(frame, 11U);
    frame[11] = (uint8_t)(crc & 0x00FFU);
    frame[12] = (uint8_t)(crc >> 8);
    Test_CommLoadRx(frame, sizeof(frame));
    BmsComm_Poll();
    assert(g_test_tx_len == 5U);
    assert(g_test_tx_stream[1] == (uint8_t)(BMS_SCI_FRAME_CMD_WRITE_MULTI | 0x80U));
    assert(g_test_tx_stream[2] == BMS_SCI_FRAME_ERROR_CMD_INVALID);

    BmsComm_Init(&ctx, &cfg);
    frame[0] = BMS_SCI_FRAME_SLAVE_ADDR;
    frame[1] = BMS_SCI_FRAME_CMD_WRITE_MULTI;
    frame[2] = 0x21U;
    frame[3] = 0x1FU;
    frame[4] = 0x00U;
    frame[5] = 0x02U;
    frame[6] = 0x04U;
    frame[7] = 0x00U;
    frame[8] = 0x64U;
    frame[9] = 0x00U;
    frame[10] = 0x65U;
    crc = Test_CommCrc16Rtu(frame, 11U);
    frame[11] = (uint8_t)(crc & 0x00FFU);
    frame[12] = (uint8_t)(crc >> 8);
    Test_CommLoadRx(frame, sizeof(frame));
    BmsComm_Poll();
    assert(g_test_tx_len == 5U);
    assert(g_test_tx_stream[1] == (uint8_t)(BMS_SCI_FRAME_CMD_WRITE_MULTI | 0x80U));
    assert(g_test_tx_stream[2] == BMS_SCI_FRAME_ERROR_ADDR_INVALID);

    BmsComm_Init(&ctx, &cfg);
    frame[0] = BMS_SCI_FRAME_SLAVE_ADDR;
    frame[1] = BMS_SCI_FRAME_CMD_WRITE_MULTI;
    frame[2] = 0x21U;
    frame[3] = 0x00U;
    frame[4] = 0x00U;
    frame[5] = 0x02U;
    frame[6] = 0x04U;
    frame[7] = 0x10U;
    frame[8] = 0x68U;
    frame[9] = 0x0FU;
    frame[10] = 0xA0U;
    crc = Test_CommCrc16Rtu(frame, 11U);
    frame[11] = (uint8_t)(crc & 0x00FFU);
    frame[12] = (uint8_t)(crc >> 8);
    Test_CommLoadRx(frame, sizeof(frame));
    BmsComm_Poll();
    assert(g_test_tx_len == 6U);
    assert(g_test_tx_stream[0] == BMS_SCI_FRAME_SLAVE_ADDR);
    assert(g_test_tx_stream[1] == BMS_SCI_FRAME_CMD_WRITE_MULTI);
    assert(g_test_tx_stream[2] == 0x21U);
    assert(g_test_tx_stream[3] == 0x00U);
    assert(g_test_tx_stream[4] == 0x00U);
    assert(g_test_tx_stream[5] == 0x02U);
}

static void Test_CommShouldDispatchCustomerFrames(void)
{
    BmsContext ctx;
    BmsConfig cfg = BMS_DEFAULT_CONFIG;
    const BmsCommStats *stats;
    uint8_t status_frame[4];

    memset(&ctx, 0, sizeof(ctx));
    ctx.run_state = BMS_RUN_DISCHARGE;
    ctx.power_state = BMS_POWER_ACTIVE;
    ctx.fault_level = BMS_FAULT_LEVEL_WARN;
    ctx.estimator.soc_permille = 880U;
    ctx.sample.cell_count = 16U;
    ctx.sample.temp_count = 2U;

    BmsComm_Init(&ctx, &cfg);

    status_frame[0] = BMS_CUSTOM_FRAME_SOF;
    status_frame[1] = BMS_CUSTOM_FRAME_CMD_STATUS;
    status_frame[2] = 0U;
    status_frame[3] = (uint8_t)(status_frame[0] ^ status_frame[1] ^ status_frame[2]);

    Test_CommLoadRx(status_frame, sizeof(status_frame));
    BmsComm_Poll();

    assert(g_test_tx_len == 11U);
    assert(g_test_tx_stream[0] == BMS_CUSTOM_FRAME_SOF);
    assert(g_test_tx_stream[1] == BMS_CUSTOM_FRAME_CMD_STATUS);
    assert(g_test_tx_stream[3] == BMS_CUSTOM_FRAME_STATUS_OK);
    assert(g_test_tx_stream[4] == BMS_RUN_DISCHARGE);
    assert(g_test_tx_stream[5] == BMS_POWER_ACTIVE);
    assert(g_test_tx_stream[6] == 88U);
    assert(g_test_tx_stream[7] == BMS_FAULT_LEVEL_WARN);

    stats = BmsComm_GetStats();
    assert(stats->rx_frames_ok == 1U);
    assert(stats->tx_frames == 1U);
}

int main(void)
{
    Test_ProtectionShouldTripCellOv();
    Test_BalanceShouldEnableOnRest();
    Test_SocSohShouldConverge();
    Test_PowerShouldStayActiveWhenCharging();
    Test_PowerShouldEnterIdleAndSleepWhenQuiet();
    Test_PowerShouldStayActiveOnProtectFault();
    Test_PowerShouldStayActiveWhenCommPending();
    Test_NvramShouldRoundTrip();
    Test_NvramShouldDeferSave();
    Test_EventLogShouldCaptureTransitions();
    Test_ParamProfileShouldProvideVariants();
    Test_ParamCodecShouldRoundTripSleepStrategy();
    Test_FaultSeverityShouldClassify();
    Test_FlashBackendShouldExposeLayout();
    Test_SocShouldUseChemistrySpecificOcv();
    Test_SohShouldRejectInvalidLearningWindow();
    Test_BalanceShouldLimitParallelCells();
    Test_SciShouldExposeExtendedPages();
    Test_SciShouldReportAccess();
    Test_SciShouldReadIdentityBlocks();
    Test_SciShouldHandleControlCommands();
    Test_SciShouldWriteLowPowerParams();
    Test_SciWriteShouldRequestDeferredSave();
    Test_CommShouldDispatchSciFrames();
    Test_CommShouldReportSciExceptions();
    Test_CommShouldHandleSciBroadcastWriteWithoutResponse();
    Test_CommShouldValidateSciMultiWrite();
    Test_CommShouldDispatchCustomerFrames();
    return 0;
}
