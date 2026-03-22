#include "bms_bq76940_bridge.h"

#include <string.h>

bool BmsBq76940Bridge_Init(void) { return false; }
bool BmsBq76940Bridge_Wake(void) { return false; }
bool BmsBq76940Bridge_SetChargeEnable(bool enable) { (void)enable; return false; }
bool BmsBq76940Bridge_SetDischargeEnable(bool enable) { (void)enable; return false; }
bool BmsBq76940Bridge_SetBalanceMask(uint32_t balance_mask) { (void)balance_mask; return false; }
bool BmsBq76940Bridge_EnterIdle(void) { return false; }
bool BmsBq76940Bridge_EnterSleep(void) { return false; }
bool BmsBq76940Bridge_EnterShip(void) { return false; }
bool BmsBq76940Bridge_ClearFaults(void) { return false; }

bool BmsBq76940Bridge_Sample(BmsBq76940BridgeSample *sample, BmsBq76940BridgeFaults *faults)
{
    if ((sample == 0) || (faults == 0))
    {
        return false;
    }

    memset(sample, 0, sizeof(*sample));
    memset(faults, 0, sizeof(*faults));
    return false;
}
