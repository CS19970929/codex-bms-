#include "bms_sh367305_bridge.h"

/*
 * Reference bridge for the SH367305 project in ch573-bms-master.
 *
 * Intended include/source dependencies from the reference project:
 * - afe.h
 * - sh367305.h
 * - includes.h
 *
 * This file is not part of the default host build.
 * Add the ch573-bms-master include paths and source objects in the target project.
 */

#include "afe.h"
#include "sh367305.h"

static uint8_t BmsSh367305_ClampCellCount(uint8_t count)
{
    return (count <= BMS_MAX_CELLS) ? count : BMS_MAX_CELLS;
}

static uint8_t BmsSh367305_ClampTempCount(uint8_t count)
{
    return (count <= BMS_MAX_TEMPS) ? count : BMS_MAX_TEMPS;
}

bool BmsSh367305Bridge_Init(void)
{
    AFE_Init();
    return true;
}

bool BmsSh367305Bridge_Wake(void)
{
    Sh_SetRunMode(0x00U);
    return true;
}

bool BmsSh367305Bridge_Sample(BmsSh367305BridgeSample *sample, BmsSh367305BridgeFaults *faults)
{
    uint8_t i;
    uint8_t temp_count = 0U;

    if ((sample == 0) || (faults == 0))
    {
        return false;
    }

    AFE_Process();

    sample->cell_count = BmsSh367305_ClampCellCount(CELL_NUMS);
    sample->pack_mv = afeInfo.SumBatteryPackVolt;
    sample->charger_present = (afeInfo.State_RT & 0x0002U) != 0U;
    sample->load_present = (afeInfo.State_RT & 0x0001U) != 0U;

    if (afeInfo.DsgCurrent > 0U)
    {
        sample->current_ma = -(int32_t)afeInfo.DsgCurrent;
    }
    else
    {
        sample->current_ma = (int32_t)afeInfo.ChgCurrent;
    }

    for (i = 0U; i < sample->cell_count; ++i)
    {
        sample->cell_mv[i] = afeInfo.CellVolt[i];
    }

    if (afeInfo.ShTemp[0] != 0U)
    {
        sample->temp_dC[temp_count++] = (int16_t)((int32_t)afeInfo.ShTemp[0] - 2731L);
    }
    if ((afeInfo.ShTemp[1] != 0U) && (temp_count < BMS_MAX_TEMPS))
    {
        sample->temp_dC[temp_count++] = (int16_t)((int32_t)afeInfo.ShTemp[1] - 2731L);
    }
    if ((afeInfo.MosTemp != 0U) && (temp_count < BMS_MAX_TEMPS))
    {
        sample->temp_dC[temp_count++] = (int16_t)((int32_t)afeInfo.MosTemp - 2731L);
    }
    if ((afeInfo.BalanceTemp != 0U) && (temp_count < BMS_MAX_TEMPS))
    {
        sample->temp_dC[temp_count++] = (int16_t)((int32_t)afeInfo.BalanceTemp - 2731L);
    }
    sample->temp_count = BmsSh367305_ClampTempCount(temp_count);

    faults->cell_ov = ((afeInfo.AFE_State_RT & 0x0004U) != 0U) || ((afeInfo.State_RT & 0x0004U) != 0U);
    faults->cell_uv = ((afeInfo.AFE_State_RT & 0x0008U) != 0U) || ((afeInfo.State_RT & 0x0008U) != 0U);
    faults->chg_oc = ((afeInfo.AFE_State_RT & 0x0010U) != 0U) || ((afeInfo.State_RT & 0x0010U) != 0U);
    faults->dsg_oc = ((afeInfo.AFE_State_RT & 0x0020U) != 0U) || ((afeInfo.State_RT & 0x0020U) != 0U);
    faults->short_circuit = ((afeInfo.AFE_State_RT & 0x0200U) != 0U) || ((afeInfo.State_RT & 0x0200U) != 0U);
    faults->chg_ot = (afeInfo.AFE_State_RT2 & 0x02U) != 0U;
    faults->chg_ut = (afeInfo.AFE_State_RT2 & 0x01U) != 0U;
    faults->dsg_ot = (afeInfo.AFE_State_RT2 & 0x08U) != 0U;
    faults->dsg_ut = (afeInfo.AFE_State_RT2 & 0x04U) != 0U;
    faults->sensor_fault = ((afeInfo.AFE_State_RT & 0x4000U) != 0U) ||
                           ((afeInfo.State_RT & 0x4000U) != 0U) ||
                           ((afeInfo.AFE_State_RT2 & 0x10U) != 0U);
    return true;
}

bool BmsSh367305Bridge_SetChargeEnable(bool enable)
{
    if (enable)
    {
        Sh_OpenChgMos();
    }
    else
    {
        Sh_ShutDChgMos();
    }
    return true;
}

bool BmsSh367305Bridge_SetDischargeEnable(bool enable)
{
    if (enable)
    {
        Sh_OpenDsgMos();
    }
    else
    {
        Sh_ShutDDsgMos();
    }
    return true;
}

bool BmsSh367305Bridge_SetBalanceMask(uint32_t balance_mask)
{
    uint8_t i;

    Sh_DisableBalance();
    for (i = 0U; i < BmsSh367305_ClampCellCount(CELL_NUMS); ++i)
    {
        if ((balance_mask & (1UL << i)) != 0UL)
        {
            Sh_SetBalance(i);
        }
    }
    return true;
}

bool BmsSh367305Bridge_EnterIdle(void)
{
    Sh_SetRunMode(0x01U);
    return true;
}

bool BmsSh367305Bridge_EnterSleep(void)
{
    Sh_SetRunMode(0x02U);
    return true;
}

bool BmsSh367305Bridge_EnterShip(void)
{
    Sh_SetRunMode(0x02U);
    return true;
}

bool BmsSh367305Bridge_ClearFaults(void)
{
    Sh_ClrFlag();
    return true;
}
