#include "bms_sh367309_bridge.h"

/*
 * Example only.
 * Replace the body with real symbols from the target project.
 */

bool BmsSh367309Bridge_Init(void)
{
    return true;
}

bool BmsSh367309Bridge_Wake(void)
{
    return true;
}

bool BmsSh367309Bridge_Sample(BmsSh367309BridgeSample *sample, BmsSh367309BridgeFaults *faults)
{
    (void)sample;
    (void)faults;
    return false;
}

bool BmsSh367309Bridge_SetChargeEnable(bool enable)
{
    (void)enable;
    return true;
}

bool BmsSh367309Bridge_SetDischargeEnable(bool enable)
{
    (void)enable;
    return true;
}

bool BmsSh367309Bridge_SetBalanceMask(uint32_t balance_mask)
{
    (void)balance_mask;
    return true;
}

bool BmsSh367309Bridge_EnterIdle(void)
{
    return true;
}

bool BmsSh367309Bridge_EnterSleep(void)
{
    return true;
}

bool BmsSh367309Bridge_EnterShip(void)
{
    return true;
}

bool BmsSh367309Bridge_ClearFaults(void)
{
    return true;
}
