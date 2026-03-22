#include "bms_sh3673520_bridge.h"

/*
 * Reference bridge for the official SH3673520 demo project.
 *
 * Intended include/source dependencies from the demo project:
 * - Common.h
 * - AFE.H
 * - Calculate.h
 * - LowPower.H
 *
 * This file is not part of the default host build.
 * Add the official demo include paths and source objects in the target project.
 */

#include "Common.h"
#include "AFE.H"
#include "Calculate.h"

#ifndef AFE_Mode_Idle
#define AFE_Mode_Idle      0x55
#define AFE_Mode_Sleep     0xAA
#define AFE_Mode_PowerDown 0x33
#endif

static uint8_t BmsSh3673520_TempCount(void)
{
    return 4U;
}

bool BmsSh3673520Bridge_Init(void)
{
    return SH_AFE_RegisterInit();
}

bool BmsSh3673520Bridge_Wake(void)
{
    SH_AFE_WorkModeConfig(AFE_Mode_Normal);
    return true;
}

bool BmsSh3673520Bridge_Sample(BmsSh3673520BridgeSample *sample, BmsSh3673520BridgeFaults *faults)
{
    uint8_t i;

    if ((sample == 0) || (faults == 0))
    {
        return false;
    }

    if (SH_AFE_ReadRegister(Info.ucCellNum, BmsSh3673520_TempCount()) != 0U)
    {
        return false;
    }

    SH_AFE_GetBattInfo(Info.ucCellNum, BmsSh3673520_TempCount(), Info.bHighSide);

    sample->cell_count = (Info.ucCellNum <= BMS_MAX_CELLS) ? Info.ucCellNum : BMS_MAX_CELLS;
    sample->temp_count = BmsSh3673520_TempCount();
    sample->pack_mv = Info.uiVoltage2;
    sample->current_ma = Info.siCADCCurr;
    sample->charger_present = (Info.uiVCHGD != 0U);
    sample->load_present = (Info.bDSGING != 0U);

    for (i = 0U; i < sample->cell_count; ++i)
    {
        sample->cell_mv[i] = (uint16_t)Info.ssVCell[i];
    }

    for (i = 0U; (i < sample->temp_count) && (i < BMS_MAX_TEMPS); ++i)
    {
        sample->temp_dC[i] = (int16_t)((int32_t)Info.usTemp[i] - 2731);
    }

    faults->cell_ov = (Info.bOV != 0U) || (Info.bPACKOV != 0U);
    faults->cell_uv = (Info.bUV != 0U) || (Info.bPACKUV != 0U);
    faults->chg_oc = (Info.bOCC != 0U);
    faults->dsg_oc = (Info.bOCD1 != 0U) || (Info.bOCD2 != 0U);
    faults->short_circuit = (Info.bSC != 0U);
    faults->chg_ot = (Info.bOTC != 0U);
    faults->chg_ut = (Info.bUTC != 0U);
    faults->dsg_ot = (Info.bOTD != 0U);
    faults->dsg_ut = (Info.bUTD != 0U);
    faults->sensor_fault = (Info.bAFE_ERR != 0U);
    return true;
}

bool BmsSh3673520Bridge_SetChargeEnable(bool enable)
{
    SH_AFE_SetChgMos(enable ? SH_ENABLE : SH_DISABLE);
    return true;
}

bool BmsSh3673520Bridge_SetDischargeEnable(bool enable)
{
    SH_AFE_SetDsgMos(enable ? SH_ENABLE : SH_DISABLE);
    return true;
}

bool BmsSh3673520Bridge_SetBalanceMask(uint32_t balance_mask)
{
    SH_AFE_BalanceConfig(balance_mask);
    return true;
}

bool BmsSh3673520Bridge_EnterIdle(void)
{
    SH_AFE_WorkModeConfig(AFE_Mode_Idle);
    return true;
}

bool BmsSh3673520Bridge_EnterSleep(void)
{
    SH_AFE_WorkModeConfig(AFE_Mode_Sleep);
    return true;
}

bool BmsSh3673520Bridge_EnterShip(void)
{
    SH_AFE_WorkModeConfig(AFE_Mode_PowerDown);
    return true;
}

bool BmsSh3673520Bridge_ClearFaults(void)
{
    SH_AFE_ClearAllProtectFlag();
    return true;
}
