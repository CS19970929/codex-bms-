#include "bms_sh367309_bridge.h"

/*
 * Reference bridge for the existing SH367309 project in this workspace.
 *
 * Notes:
 * 1. This file lives only in the standalone template project.
 * 2. It does not modify the original project.
 * 3. To compile it, add the original project's include paths and sources.
 */

#include "../../Code/Source/main.h"

static uint16_t BmsSwap16(uint16_t value)
{
    return (uint16_t)((value >> 8) | (value << 8));
}

bool BmsSh367309Bridge_Init(void)
{
    InitAFE1();
    return true;
}

bool BmsSh367309Bridge_Wake(void)
{
    App_WakeUpAFE();
    return true;
}

bool BmsSh367309Bridge_Sample(BmsSh367309BridgeSample *sample, BmsSh367309BridgeFaults *faults)
{
    uint8_t i;

    if ((sample == 0) || (faults == 0))
    {
        return false;
    }

    if (UpdateVoltageFromBqMaximo() == 0U)
    {
        return false;
    }

    memset(sample, 0, sizeof(*sample));
    memset(faults, 0, sizeof(*faults));

    sample->cell_count = SeriesNum;
    sample->temp_count = 3U;
    sample->pack_mv = SH367309_Read_AFE1.u32VBat;

    if (g_stCellInfoReport.u16Ichg > 0U)
    {
        sample->current_ma = (int32_t)g_stCellInfoReport.u16Ichg * 100;
    }
    else if (g_stCellInfoReport.u16IDischg > 0U)
    {
        sample->current_ma = -((int32_t)g_stCellInfoReport.u16IDischg * 100);
    }
    else
    {
        sample->current_ma = 0;
    }

    for (i = 0U; (i < sample->cell_count) && (i < BMS_SH367309_MAX_CELLS); ++i)
    {
        sample->cell_mv[i] = SH367309_Read_AFE1.u16VCell[i];
    }

    for (i = 0U; (i < sample->temp_count) && (i < BMS_SH367309_MAX_TEMPS); ++i)
    {
        sample->temp_dC[i] = (int16_t)SH367309_Read_AFE1.u16TempBat[i];
    }

    faults->cell_ov = (SH367309_Reg_Store.REG_BSTATUS1.bits.OV != 0U);
    faults->cell_uv = (SH367309_Reg_Store.REG_BSTATUS1.bits.UV != 0U);
    faults->chg_oc = (SH367309_Reg_Store.REG_BSTATUS1.bits.OCC != 0U);
    faults->dsg_oc = (SH367309_Reg_Store.REG_BSTATUS1.bits.OCD1 != 0U) ||
                     (SH367309_Reg_Store.REG_BSTATUS1.bits.OCD2 != 0U);
    faults->short_circuit = (SH367309_Reg_Store.REG_BSTATUS1.bits.SC != 0U);
    faults->chg_ut = (SH367309_Reg_Store.REG_BSTATUS2.bits.UTC != 0U);
    faults->chg_ot = (SH367309_Reg_Store.REG_BSTATUS2.bits.OTC != 0U);
    faults->dsg_ut = (SH367309_Reg_Store.REG_BSTATUS2.bits.UTD != 0U);
    faults->dsg_ot = (SH367309_Reg_Store.REG_BSTATUS2.bits.OTD != 0U);
    faults->sensor_fault = (System_ERROR_UserCallback(ERROR_STATUS_TEMP_BREAK) != 0U);

    return true;
}

bool BmsSh367309Bridge_SetChargeEnable(bool enable)
{
    SH367309_DriverMos_Ctrl(GPIO_CHG, enable ? 1U : 0U);
    return true;
}

bool BmsSh367309Bridge_SetDischargeEnable(bool enable)
{
    SH367309_DriverMos_Ctrl(GPIO_DSG, enable ? 1U : 0U);
    return true;
}

bool BmsSh367309Bridge_SetBalanceMask(uint32_t balance_mask)
{
    uint16_t afe_mask;

    afe_mask = BmsSwap16((uint16_t)(balance_mask & 0xFFFFU));
    return (MTPWrite(MTP_BALANCEH, 2U, (UINT8 *)&afe_mask) != 0U);
}

bool BmsSh367309Bridge_EnterIdle(void)
{
    AFE_IDLE();
    return true;
}

bool BmsSh367309Bridge_EnterSleep(void)
{
    AFE_Sleep();
    return true;
}

bool BmsSh367309Bridge_EnterShip(void)
{
    AFE_SHIP();
    return true;
}

bool BmsSh367309Bridge_ClearFaults(void)
{
    return (AFE_CheckStatus() == 0U);
}
