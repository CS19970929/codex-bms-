#include "bms_param_profile.h"
#include "bms_cfg.h"

static const BmsParamProfile g_profiles[] = {
    {
        BMS_PROFILE_LFP_16S_100AH,
        "LFP 16S 100Ah",
        BMS_CHEM_LFP,
        16U,
        100000U,
        BMS_DEFAULT_CONFIG
    },
    {
        BMS_PROFILE_LFP_15S_30AH,
        "LFP 15S 30Ah",
        BMS_CHEM_LFP,
        15U,
        30000U,
        {
            3800U, 3650U, 2500U, 2800U,
            550, 500, -50, 20,
            650, 600, -200, -150,
            3400U, 15U, 6U,
            300U, 30U,
            30000U, 30000U, 21000U, 80U,
            300U, 3000U, 300U,
            1200U, 300U, 1500U,
            3600U, 2800U, 250U, 100U,
            4000U, 1200U
        }
    },
    {
        BMS_PROFILE_NCM_13S_20AH,
        "NCM 13S 20Ah",
        BMS_CHEM_NCM,
        13U,
        20000U,
        {
            4250U, 4150U, 2700U, 3000U,
            500, 450, 0, 50,
            600, 550, -200, -150,
            3950U, 20U, 8U,
            240U, 30U,
            20000U, 20000U, 14000U, 60U,
            300U, 2400U, 300U,
            900U, 300U, 1200U,
            4180U, 3000U, 200U, 80U,
            3000U, 1000U
        }
    }
};

const BmsParamProfile *BmsParamProfile_Get(BmsParamProfileId id)
{
    uint32_t i;

    for (i = 0U; i < (uint32_t)(sizeof(g_profiles) / sizeof(g_profiles[0])); ++i)
    {
        if (g_profiles[i].id == id)
        {
            return &g_profiles[i];
        }
    }
    return 0;
}

const BmsParamProfile *BmsParamProfile_GetDefault(void)
{
    return &g_profiles[0];
}
