#include "bms_bq76940_bridge.h"

/*
 * Reference bridge for the BMS_freertos BQ76940 project.
 *
 * Intended include/source dependencies from the reference project:
 * - drv_softi2c_bq769x0.h
 * - bms_hal_control.h
 * - bms_hal_monitor.h
 * - bms_monitor.h
 * - bms_global.h
 *
 * This file is not part of the default host build.
 */

#include "drv_softi2c_bq769x0.h"
#include "bms_hal_control.h"
#include "bms_hal_monitor.h"
#include "bms_monitor.h"
#include "bms_global.h"

static BMS_CellIndexTypedef BmsBq76940_MaskToCellIndex(uint32_t mask)
{
    return (BMS_CellIndexTypedef)(mask & (uint32_t)BMS_CELL_ALL);
}

bool BmsBq76940Bridge_Init(void)
{
    BMS_SysInitialize();
    return true;
}

bool BmsBq76940Bridge_Wake(void)
{
    BMS_HalCtrlWakeup();
    return true;
}

bool BmsBq76940Bridge_Sample(BmsBq76940BridgeSample *sample, BmsBq76940BridgeFaults *faults)
{
    uint8_t i;

    if ((sample == 0) || (faults == 0))
    {
        return false;
    }

    Bms_HalMonitorCellVoltage();
    Bms_HalMonitorBatteryVoltage();
    Bms_HalMonitorBatteryCurrent();
    Bms_HalMonitorCellTemperature();

    sample->cell_count = (BMS_GlobalParam.Cell_Real_Number <= BMS_MAX_CELLS) ?
                         BMS_GlobalParam.Cell_Real_Number : BMS_MAX_CELLS;
    sample->temp_count = (BMS_MonitorData.CellTempEffectiveNumber <= BMS_MAX_TEMPS) ?
                         BMS_MonitorData.CellTempEffectiveNumber : BMS_MAX_TEMPS;
    sample->pack_mv = (uint32_t)(BMS_MonitorData.BatteryVoltage * 1000.0f);
    sample->current_ma = (int32_t)(BMS_MonitorData.BatteryCurrent * 1000.0f);
    sample->charger_present = (BMS_GlobalParam.SysMode == BMS_MODE_CHARGE);
    sample->load_present = Bms_HalMonitorLoadDetect();

    for (i = 0U; i < sample->cell_count; ++i)
    {
        sample->cell_mv[i] = (uint16_t)(BMS_MonitorData.CellVoltage[i] * 1000.0f);
    }

    for (i = 0U; i < sample->temp_count; ++i)
    {
        sample->temp_dC[i] = (int16_t)(BMS_MonitorData.CellTemp[i] * 10.0f);
    }

    faults->cell_ov = Registers.SysStatus.StatusBit.OV != 0U;
    faults->cell_uv = Registers.SysStatus.StatusBit.UV != 0U;
    faults->chg_oc = (sample->current_ma > 0) && (Registers.SysStatus.StatusBit.OCD != 0U);
    faults->dsg_oc = (sample->current_ma < 0) && (Registers.SysStatus.StatusBit.OCD != 0U);
    faults->short_circuit = (Registers.SysStatus.StatusBit.SCD != 0U);
    faults->sensor_fault = (BMS_MonitorData.CellTempEffectiveNumber == 0U);
    return true;
}

bool BmsBq76940Bridge_SetChargeEnable(bool enable)
{
    BMS_HalCtrlCharge(enable ? BMS_STATE_ENABLE : BMS_STATE_DISABLE);
    return true;
}

bool BmsBq76940Bridge_SetDischargeEnable(bool enable)
{
    BMS_HalCtrlDischarge(enable ? BMS_STATE_ENABLE : BMS_STATE_DISABLE);
    return true;
}

bool BmsBq76940Bridge_SetBalanceMask(uint32_t balance_mask)
{
    uint8_t i;
    BMS_CellIndexTypedef index_mask = BmsBq76940_MaskToCellIndex(balance_mask);

    for (i = 0U; i < BMS_GlobalParam.Cell_Real_Number; ++i)
    {
        BMS_HalCtrlCellsBalance((BMS_CellIndexTypedef)(1UL << i),
                                (index_mask & (1UL << i)) ? BMS_STATE_ENABLE : BMS_STATE_DISABLE);
    }
    return true;
}

bool BmsBq76940Bridge_EnterIdle(void)
{
    return true;
}

bool BmsBq76940Bridge_EnterSleep(void)
{
    BMS_HalCtrlSleep();
    return true;
}

bool BmsBq76940Bridge_EnterShip(void)
{
    BMS_HalCtrlSleep();
    return true;
}

bool BmsBq76940Bridge_ClearFaults(void)
{
    return true;
}
