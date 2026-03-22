#include "bms_sh367305_bridge.h"

#include <string.h>

bool BmsSh367305Bridge_Init(void) { return false; }
bool BmsSh367305Bridge_Wake(void) { return false; }
bool BmsSh367305Bridge_SetChargeEnable(bool enable) { (void)enable; return false; }
bool BmsSh367305Bridge_SetDischargeEnable(bool enable) { (void)enable; return false; }
bool BmsSh367305Bridge_SetBalanceMask(uint32_t balance_mask) { (void)balance_mask; return false; }
bool BmsSh367305Bridge_EnterIdle(void) { return false; }
bool BmsSh367305Bridge_EnterSleep(void) { return false; }
bool BmsSh367305Bridge_EnterShip(void) { return false; }
bool BmsSh367305Bridge_ClearFaults(void) { return false; }

bool BmsSh367305Bridge_Sample(BmsSh367305BridgeSample *sample, BmsSh367305BridgeFaults *faults)
{
    if ((sample == 0) || (faults == 0))
    {
        return false;
    }

    memset(sample, 0, sizeof(*sample));
    memset(faults, 0, sizeof(*faults));
    return false;
}
