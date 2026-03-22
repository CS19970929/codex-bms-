cmake_minimum_required(VERSION 3.16)

project(bms_baremetal_template C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
enable_testing()

option(BMS_TEMPLATE_BUILD_HOST "Build host-side template check target" ON)
option(BMS_TEMPLATE_USE_REFERENCE_SH367309 "Use reference SH367309 bridge against workspace project" OFF)

set(BMS_TEMPLATE_CORE_SOURCES
    src/comm/bms_comm.c
    src/core/bms_afe.c
    src/core/bms_algo.c
    src/core/bms_app.c
    src/core/bms_param_codec.c
    src/core/bms_param_profile.c
    src/storage/bms_event_log.c
    src/storage/bms_nvram.c
    src/storage/bms_nvram_flash_port_stub.c
    src/policy/bms_policy_protection.c
    src/policy/bms_policy_balance.c
    src/policy/bms_policy_soc.c
    src/policy/bms_policy_soh.c
    src/policy/bms_policy_power.c
    src/app/bms_scheduler.c
    src/protocol/bms_protocol_sci.c
    src/protocol/bms_protocol_customer_frame.c
    src/protocol/bms_protocol_sci_frame.c
    src/protocol/bms_protocol_registry.c
    src/protocol/bms_protocol_sci_map.c
    src/protocol/bms_protocol_snapshot.c
    src/protocol/bms_identity.c
    src/port/sh367309/bms_afe_sh367309.c
    src/port/sh367305/bms_afe_sh367305.c
    src/port/sh3673520/bms_afe_sh3673520.c
    src/port/bq76940/bms_afe_bq76940.c
)

set(BMS_TEMPLATE_DEFAULT_PORT_SOURCES
    src/app/bms_board_stub.c
    src/port/sh367309/bms_sh367309_bridge_stub.c
    src/port/sh367305/bms_sh367305_bridge_stub.c
    src/port/sh3673520/bms_sh3673520_bridge_stub.c
    src/port/bq76940/bms_bq76940_bridge_stub.c
)

set(BMS_TEMPLATE_PROJECT_PORT_SOURCES
    project_port/bms_board_stm32f0_stdperiph_project.c
    project_port/bms_sh367309_bridge_project_example.c
)

if(BMS_TEMPLATE_BUILD_HOST)
    add_executable(bms_template_host
        src/app/main_template.c
        ${BMS_TEMPLATE_CORE_SOURCES}
        ${BMS_TEMPLATE_DEFAULT_PORT_SOURCES}
    )

    target_include_directories(bms_template_host PRIVATE
        src/core
        src/app
        src/comm
        src/storage
        src/policy
        src/protocol
        src/port/sh367309
        src/port/sh367305
        src/port/sh3673520
        src/port/bq76940
    )

    target_compile_options(bms_template_host PRIVATE
        -Wall
        -Wextra
        -Werror
    )
endif()

add_library(bms_template_core STATIC
    ${BMS_TEMPLATE_CORE_SOURCES}
    ${BMS_TEMPLATE_PROJECT_PORT_SOURCES}
)

target_include_directories(bms_template_core PUBLIC
    src/core
    src/app
    src/comm
    src/storage
    src/policy
    src/protocol
    src/port/sh367309
    src/port/sh367305
    src/port/sh3673520
    src/port/bq76940
    src/port/stm32f0
)

if(BMS_TEMPLATE_USE_REFERENCE_SH367309)
    target_sources(bms_template_core PRIVATE
        project_port/bms_sh367309_bridge_workspace.c
    )
endif()

if(BMS_TEMPLATE_BUILD_HOST)
    add_executable(bms_template_policy_smoke
        tests/host/test_policy_smoke.c
        src/core/bms_algo.c
        src/core/bms_param_codec.c
        src/core/bms_param_profile.c
        src/comm/bms_comm.c
        src/storage/bms_event_log.c
        src/storage/bms_nvram.c
        src/storage/bms_nvram_flash_port_stub.c
        src/protocol/bms_protocol_sci.c
        src/protocol/bms_protocol_customer_frame.c
        src/protocol/bms_protocol_sci_frame.c
        src/protocol/bms_protocol_registry.c
        src/protocol/bms_protocol_sci_map.c
        src/protocol/bms_protocol_snapshot.c
        src/protocol/bms_identity.c
        src/policy/bms_policy_protection.c
        src/policy/bms_policy_balance.c
        src/policy/bms_policy_soc.c
        src/policy/bms_policy_soh.c
        src/policy/bms_policy_power.c
    )

    target_include_directories(bms_template_policy_smoke PRIVATE
        src/core
        src/app
        src/comm
        src/storage
        src/policy
        src/protocol
    )

    target_compile_options(bms_template_policy_smoke PRIVATE
        -Wall
        -Wextra
        -Werror
    )

    add_test(NAME bms_template_policy_smoke COMMAND bms_template_policy_smoke)
endif()
