#ifndef BMS_PARAM_PROFILE_H
#define BMS_PARAM_PROFILE_H

#include "bms_types.h"

typedef enum
{
    BMS_CHEM_LFP = 0,
    BMS_CHEM_NCM
} BmsChemistry;

typedef enum
{
    BMS_PROFILE_LFP_16S_100AH = 0,
    BMS_PROFILE_LFP_15S_30AH,
    BMS_PROFILE_NCM_13S_20AH
} BmsParamProfileId;

typedef struct
{
    BmsParamProfileId id;
    const char *name;
    BmsChemistry chemistry;
    uint8_t series_cells;
    uint32_t nominal_capacity_mah;
    BmsConfig config;
} BmsParamProfile;

const BmsParamProfile *BmsParamProfile_Get(BmsParamProfileId id);
const BmsParamProfile *BmsParamProfile_GetDefault(void);

#endif
