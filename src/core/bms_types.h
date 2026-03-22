#ifndef BMS_TYPES_H
#define BMS_TYPES_H

#include <stdint.h>
#include <stdbool.h>

#define BMS_MAX_CELLS 32U
#define BMS_MAX_TEMPS 8U

typedef enum
{
    BMS_AFE_NONE = 0,
    BMS_AFE_SH367305,
    BMS_AFE_SH367309,
    BMS_AFE_SH3673520,
    BMS_AFE_BQ76940
} BmsAfeType;

typedef enum
{
    BMS_RUN_BOOT = 0,
    BMS_RUN_STANDBY,
    BMS_RUN_CHARGE,
    BMS_RUN_DISCHARGE,
    BMS_RUN_FAULT,
    BMS_RUN_SHIP
} BmsRunState;

typedef enum
{
    BMS_POWER_ACTIVE = 0,
    BMS_POWER_IDLE,
    BMS_POWER_SLEEP,
    BMS_POWER_SHIP
} BmsPowerState;

typedef enum
{
    BMS_FAULT_LEVEL_NONE = 0,
    BMS_FAULT_LEVEL_WARN,
    BMS_FAULT_LEVEL_PROTECT,
    BMS_FAULT_LEVEL_LATCH,
    BMS_FAULT_LEVEL_FATAL
} BmsFaultLevel;

typedef struct
{
    bool afe_comm_lost;
    bool cell_ov;
    bool cell_uv;
    bool chg_oc;
    bool dsg_oc;
    bool short_circuit;
    bool chg_ot;
    bool chg_ut;
    bool dsg_ot;
    bool dsg_ut;
    bool sensor_fault;
} BmsFaultBits;

typedef struct
{
    uint16_t trip_ms;
    uint16_t release_ms;
} BmsDebounceCounter;

typedef struct
{
    uint8_t cell_count;
    uint8_t temp_count;
    uint16_t cell_mv[BMS_MAX_CELLS];
    int16_t temp_dC[BMS_MAX_TEMPS];
    int32_t current_ma;
    uint32_t pack_mv;
    uint16_t cell_max_mv;
    uint16_t cell_min_mv;
    uint16_t cell_delta_mv;
    uint8_t cell_max_index;
    uint8_t cell_min_index;
    bool charger_present;
    bool load_present;
    bool valid;
} BmsSampleData;

typedef struct
{
    bool chg_enable;
    bool dsg_enable;
    uint32_t balance_mask;
    BmsPowerState power_state;
} BmsActuatorState;

typedef struct
{
    uint16_t cell_ov_th_mv;
    uint16_t cell_ov_rel_mv;
    uint16_t cell_uv_th_mv;
    uint16_t cell_uv_rel_mv;
    int16_t chg_ot_th_dC;
    int16_t chg_ot_rel_dC;
    int16_t chg_ut_th_dC;
    int16_t chg_ut_rel_dC;
    int16_t dsg_ot_th_dC;
    int16_t dsg_ot_rel_dC;
    int16_t dsg_ut_th_dC;
    int16_t dsg_ut_rel_dC;
    uint16_t balance_start_mv;
    uint16_t balance_delta_mv;
    uint16_t balance_release_mv;
    uint16_t sleep_entry_delay_s;
    uint16_t idle_entry_delay_s;
    uint32_t nominal_capacity_mah;
    uint32_t design_capacity_mah;
    uint32_t soh_learn_floor_mah;
    uint16_t current_deadband_ma;
    uint16_t fault_trip_delay_ms;
    uint16_t fault_release_delay_ms;
    uint16_t balance_min_rest_s;
    uint16_t balance_max_on_s;
    uint16_t balance_min_off_s;
    uint16_t soc_ocv_rest_s;
    uint16_t soc_full_anchor_mv;
    uint16_t soc_empty_anchor_mv;
    uint16_t soc_relax_blend_permille;
    uint16_t sleep_current_th_ma;
    uint16_t sleep_poll_interval_ms;
    uint16_t sleep_wake_window_ms;
} BmsConfig;

typedef struct
{
    uint16_t soc_permille;
    uint16_t soh_permille;
    uint32_t coulomb_mah_x100;
    uint32_t throughput_mah;
    uint32_t cycle_count_x100;
    uint32_t rest_seconds;
    uint32_t rest_ms;
    uint32_t learned_capacity_mah;
    uint32_t discharge_mah_x100_since_full;
    uint16_t ocv_soc_permille;
    bool full_anchor_seen;
    bool empty_anchor_seen;
} BmsEstimator;

typedef struct
{
    BmsDebounceCounter cell_ov;
    BmsDebounceCounter cell_uv;
    BmsDebounceCounter chg_oc;
    BmsDebounceCounter dsg_oc;
    BmsDebounceCounter short_circuit;
    BmsDebounceCounter chg_ot;
    BmsDebounceCounter chg_ut;
    BmsDebounceCounter dsg_ot;
    BmsDebounceCounter dsg_ut;
    BmsDebounceCounter sensor_fault;
    BmsDebounceCounter afe_comm_lost;
} BmsProtectionRuntime;

typedef struct
{
    uint32_t last_mask;
    uint32_t active_ms;
    uint32_t cooldown_ms;
} BmsBalanceRuntime;

typedef struct
{
    BmsAfeType afe_type;
    BmsRunState run_state;
    BmsPowerState power_state;
    BmsFaultLevel fault_level;
    BmsSampleData sample;
    BmsFaultBits faults;
    BmsActuatorState actuator;
    BmsEstimator estimator;
    BmsProtectionRuntime protection_rt;
    BmsBalanceRuntime balance_rt;
    uint32_t uptime_s;
    uint16_t idle_seconds;
    uint16_t quiet_seconds;
    bool manual_recovery_required;
    bool comm_active;
    bool balance_allowed;
} BmsContext;

#endif
