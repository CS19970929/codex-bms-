#include "bms_sh367309_bridge.h"

#if defined(__GNUC__) || defined(__clang__)
#define BMS_WEAK __attribute__((weak))
#else
#define BMS_WEAK
#endif

BMS_WEAK bool BmsSh367309Bridge_Init(void)
{
    return true;
}

BMS_WEAK bool BmsSh367309Bridge_Wake(void)
{
    return true;
}

BMS_WEAK bool BmsSh367309Bridge_Sample(BmsSh367309BridgeSample *sample, BmsSh367309BridgeFaults *faults)
{
    (void)sample;
    (void)faults;
    return false;
}

BMS_WEAK bool BmsSh367309Bridge_SetChargeEnable(bool enable)
{
    (void)enable;
    return true;
}

BMS_WEAK bool BmsSh367309Bridge_SetDischargeEnable(bool enable)
{
    (void)enable;
    return true;
}

BMS_WEAK bool BmsSh367309Bridge_SetBalanceMask(uint32_t balance_mask)
{
    (void)balance_mask;
    return true;
}

BMS_WEAK bool BmsSh367309Bridge_EnterIdle(void)
{
    return true;
}

BMS_WEAK bool BmsSh367309Bridge_EnterSleep(void)
{
    return true;
}

BMS_WEAK bool BmsSh367309Bridge_EnterShip(void)
{
    return true;
}

BMS_WEAK bool BmsSh367309Bridge_ClearFaults(void)
{
    return true;
}
