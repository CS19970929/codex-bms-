#include "bms_sh367309_bridge.h"

/*
 * Workspace reference bridge:
 * binds the standalone template to the current workspace SH367309 project
 * without editing any original source file.
 *
 * Build prerequisites:
 * - include Code/Source, Code/Source/conf, Code/Source/BSP, Code/Drivers,
 *   Code/STM32F0xx_StdPeriph_Driver/inc
 * - compile together with the original SH367309 source objects
 */

#include "../../Code/Source/main.h"
#include "../../Code/Source/I2C_AFE1.h"
#include "../../Code/Source/SH367309_Func.h"
#include "../../Code/Source/SH367309_DataDeal.h"

#include <string.h>

static uint16_t BmsSh367309_Swap16(uint16_t value)
{
    return (uint16_t)((value >> 8) | (value << 8));
}

static uint8_t BmsSh367309_GetTempCount(void)
{
    return 3U;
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

    sample->cell_count = (SeriesNum <= BMS_SH367309_MAX_CELLS) ? SeriesNum : BMS_SH367309_MAX_CELLS;
    sample->temp_count = BmsSh367309_GetTempCount();
    sample->pack_mv = SH367309_Read_AFE1.u32VBat;
    sample->charger_present = (SystemStatus.bits.b1Status_MOS_CHG != 0U) || (g_stCellInfoReport.u16Ichg > 0U);
    sample->load_present = (SystemStatus.bits.b1Status_MOS_DSG != 0U) || (g_stCellInfoReport.u16IDischg > 0U);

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

    for (i = 0U; i < sample->cell_count; ++i)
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
    uint16_t afe_mask = BmsSh367309_Swap16((uint16_t)(balance_mask & 0xFFFFU));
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
