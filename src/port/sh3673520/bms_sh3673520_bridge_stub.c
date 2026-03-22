#include "bms_sh3673520_bridge.h"

#include <string.h>

bool BmsSh3673520Bridge_Init(void) { return false; }
bool BmsSh3673520Bridge_Wake(void) { return false; }
bool BmsSh3673520Bridge_SetChargeEnable(bool enable) { (void)enable; return false; }
bool BmsSh3673520Bridge_SetDischargeEnable(bool enable) { (void)enable; return false; }
bool BmsSh3673520Bridge_SetBalanceMask(uint32_t balance_mask) { (void)balance_mask; return false; }
bool BmsSh3673520Bridge_EnterIdle(void) { return false; }
bool BmsSh3673520Bridge_EnterSleep(void) { return false; }
bool BmsSh3673520Bridge_EnterShip(void) { return false; }
bool BmsSh3673520Bridge_ClearFaults(void) { return false; }

bool BmsSh3673520Bridge_Sample(BmsSh3673520BridgeSample *sample, BmsSh3673520BridgeFaults *faults)
{
    if ((sample == 0) || (faults == 0))
    {
        return false;
    }

    memset(sample, 0, sizeof(*sample));
    memset(faults, 0, sizeof(*faults));
    return false;
}
