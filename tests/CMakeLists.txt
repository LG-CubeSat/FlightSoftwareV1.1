if (NOT HW_MODE)
    add_executable(eps_command_client_test
        test_eps_command_client.c
        ${CMAKE_SOURCE_DIR}/shared/csp/eps_command_client.c
    )
    target_include_directories(eps_command_client_test PRIVATE
        ${CMAKE_SOURCE_DIR}/shared/csp
        $<TARGET_PROPERTY:csp,INTERFACE_INCLUDE_DIRECTORIES>
    )
    # Only inherit libcsp's headers/config: this test supplies mock functions.
    add_dependencies(eps_command_client_test csp)
    add_test(NAME eps_command_client_test COMMAND eps_command_client_test)
    set_tests_properties(eps_command_client_test PROPERTIES TIMEOUT 5)

    add_executable(eps_communications_test test_eps_communications.c)
    target_include_directories(eps_communications_test PRIVATE
        ${CMAKE_SOURCE_DIR}/apps/obc/include
        ${CMAKE_SOURCE_DIR}/shared/csp
    )
    target_link_libraries(eps_communications_test PRIVATE obc_ipc obc_telemetry platform)
    target_compile_definitions(eps_communications_test PRIVATE
        EPS_SIM_PATH="$<TARGET_FILE:eps_sim>"
        OBC_COMMANDS_PATH="$<TARGET_FILE:obc_commands>"
        OBC_DATA_PATH="$<TARGET_FILE:obc_data>"
    )
    add_dependencies(eps_communications_test eps_sim obc_commands obc_data)
    add_test(NAME eps_communications_test COMMAND eps_communications_test)
    set_tests_properties(eps_communications_test PROPERTIES
        TIMEOUT 30
        SKIP_RETURN_CODE 77
        RESOURCE_LOCK "comms_bus_socket;obc_ipc_sockets"
    )

    add_executable(adcs_estimator_test
        test_adcs_estimator.c
        ${CMAKE_SOURCE_DIR}/apps/adcs/Application/src/control/control_math.c
        ${CMAKE_SOURCE_DIR}/apps/adcs/Application/src/estimation/kalman_filter.c
        ${CMAKE_SOURCE_DIR}/apps/adcs/Application/src/estimation/attitude_estimator.c
    )
    target_include_directories(adcs_estimator_test PRIVATE
        ${CMAKE_SOURCE_DIR}/apps/adcs/Application/include
    )
    target_link_libraries(adcs_estimator_test PRIVATE m)
    add_test(NAME adcs_estimator_test COMMAND adcs_estimator_test)
    set_tests_properties(adcs_estimator_test PROPERTIES TIMEOUT 5)

    add_executable(adcs_manager_faults_test
        test_adcs_manager_faults.c
        ${CMAKE_SOURCE_DIR}/apps/adcs/Application/src/manager/adcs_manager.c
        ${CMAKE_SOURCE_DIR}/apps/adcs/Application/src/control/control_math.c
        ${CMAKE_SOURCE_DIR}/apps/adcs/Application/src/guidance/target_generator.c
    )
    target_include_directories(adcs_manager_faults_test PRIVATE
        ${CMAKE_SOURCE_DIR}/apps/adcs/Application/include
        ${CMAKE_SOURCE_DIR}/shared/csp
    )
    target_link_libraries(adcs_manager_faults_test PRIVATE m pthread)
    add_test(NAME adcs_manager_faults_test COMMAND adcs_manager_faults_test)
    set_tests_properties(adcs_manager_faults_test PROPERTIES TIMEOUT 5)

    add_executable(comms_bus_test test_comms_bus.c)
    target_link_libraries(comms_bus_test PRIVATE platform)

    add_test(NAME comms_bus_test COMMAND comms_bus_test)
    set_tests_properties(comms_bus_test PROPERTIES
        TIMEOUT 10
        RESOURCE_LOCK comms_bus_socket
    )

    add_executable(radio_sim_test test_radio_sim.c)
    target_link_libraries(radio_sim_test PRIVATE platform)

    add_test(NAME radio_sim_test COMMAND radio_sim_test)
    set_tests_properties(radio_sim_test PROPERTIES TIMEOUT 10)

    add_executable(radio_framing_test test_radio_framing.c)
    target_link_libraries(radio_framing_test PRIVATE platform)

    add_test(NAME radio_framing_test COMMAND radio_framing_test)
    set_tests_properties(radio_framing_test PROPERTIES TIMEOUT 10)

    add_executable(comms_bus_addressing_test test_comms_bus_addressing.c)
    target_link_libraries(comms_bus_addressing_test PRIVATE platform)

    add_test(NAME comms_bus_addressing_test COMMAND comms_bus_addressing_test)
    set_tests_properties(comms_bus_addressing_test PROPERTIES
        TIMEOUT 10
        RESOURCE_LOCK comms_bus_socket
    )

    add_executable(position_command_test test_position_command.c)
    target_link_libraries(position_command_test PRIVATE csp_interface pthread)
    target_compile_definitions(position_command_test PRIVATE
        ADCS_SIM_PATH="$<TARGET_FILE:adcs_sim>"
    )
    add_dependencies(position_command_test adcs_sim)

    add_test(NAME position_command_test COMMAND position_command_test)
    set_tests_properties(position_command_test PROPERTIES
        TIMEOUT 30
        RESOURCE_LOCK comms_bus_socket
    )

    add_executable(command_ack_test test_command_ack.c)
    target_link_libraries(command_ack_test PRIVATE csp_interface pthread)
    target_compile_definitions(command_ack_test PRIVATE
        ADCS_SIM_PATH="$<TARGET_FILE:adcs_sim>"
    )
    add_dependencies(command_ack_test adcs_sim)

    add_test(NAME command_ack_test COMMAND command_ack_test)
    set_tests_properties(command_ack_test PROPERTIES
        TIMEOUT 30
        RESOURCE_LOCK comms_bus_socket
    )

    add_executable(full_constellation_test test_full_constellation.c)
    target_compile_definitions(full_constellation_test PRIVATE
        OBC_SUPERVISOR_PATH="$<TARGET_FILE:obc_supervisor>"
        ADCS_SIM_PATH="$<TARGET_FILE:adcs_sim>"
    )
    target_include_directories(full_constellation_test PRIVATE
        ${CMAKE_SOURCE_DIR}/shared/csp
    )
    add_dependencies(full_constellation_test obc_supervisor adcs_sim)

    add_test(NAME full_constellation_test COMMAND full_constellation_test)
    set_tests_properties(full_constellation_test PROPERTIES
        TIMEOUT 30
        RESOURCE_LOCK "comms_bus_socket;obc_ipc_sockets"
    )
    target_link_libraries(
        full_constellation_test
        PRIVATE
            obc_telemetry
    )

    add_executable(fdir_recovery_test test_fdir_recovery.c)
    target_compile_definitions(fdir_recovery_test PRIVATE
        OBC_SUPERVISOR_PATH="$<TARGET_FILE:obc_supervisor>"
    )
    add_dependencies(fdir_recovery_test obc_supervisor)

    add_test(NAME fdir_recovery_test COMMAND fdir_recovery_test)
    set_tests_properties(fdir_recovery_test PROPERTIES
        TIMEOUT 35
        RESOURCE_LOCK "comms_bus_socket;obc_ipc_sockets"
    )
endif()

# This is intentionally HW-only: it follows Mission's production photo path
# into platform/real/drivers/camera.c and therefore operates the physical CSI
# camera through rpicam-jpeg. It is never registered in an ordinary SIM run.
if (HW_MODE)
    add_executable(camera_hardware_test
        test_camera_hardware.c
        ${CMAKE_SOURCE_DIR}/apps/obc/mission/src/payload_commander.c
    )

    target_include_directories(camera_hardware_test PRIVATE
        ${CMAKE_SOURCE_DIR}/apps/obc/mission/include
        ${CMAKE_SOURCE_DIR}/apps/obc/radio/include
        ${CMAKE_SOURCE_DIR}/apps/obc/include
        ${CMAKE_SOURCE_DIR}/libs/RadioHandler/include
        ${CMAKE_SOURCE_DIR}/shared/interfaces
        ${CMAKE_SOURCE_DIR}/shared/csp
    )

    target_link_libraries(camera_hardware_test PRIVATE
        platform
        obc_telemetry
    )

    add_test(NAME camera_hardware_test COMMAND camera_hardware_test)
    set_tests_properties(camera_hardware_test PROPERTIES
        TIMEOUT 45
        LABELS "hardware;camera"
        RUN_SERIAL TRUE
    )
endif()

# These tests exercise code shared by SIM and the Raspberry Pi build. They
# deliberately do not link `platform`, so HW_MODE does not pull in a real
# camera, radio, or Linux I2C device just to test portable logic.
add_executable(frame_codec_test test_frame_codec.c)
target_link_libraries(frame_codec_test PRIVATE frame_codec)
add_test(NAME frame_codec_test COMMAND frame_codec_test)
set_tests_properties(frame_codec_test PROPERTIES TIMEOUT 5)

add_executable(ground_ack_test test_ground_ack.c)
target_include_directories(ground_ack_test PRIVATE ${CMAKE_SOURCE_DIR}/shared/interfaces)
add_test(NAME ground_ack_test COMMAND ground_ack_test)
set_tests_properties(ground_ack_test PROPERTIES TIMEOUT 5)

add_executable(obc_ipc_test test_obc_ipc.c)
target_link_libraries(obc_ipc_test PRIVATE obc_ipc)
add_test(NAME obc_ipc_test COMMAND obc_ipc_test)
set_tests_properties(obc_ipc_test PROPERTIES
    TIMEOUT 5
    RESOURCE_LOCK obc_ipc_sockets
)

add_executable(ssdv_roundtrip_test test_ssdv_roundtrip.c)
target_link_libraries(ssdv_roundtrip_test PRIVATE obc_ssdv_codec)
add_test(NAME ssdv_roundtrip_test COMMAND ssdv_roundtrip_test)
set_tests_properties(ssdv_roundtrip_test PROPERTIES TIMEOUT 5)

add_executable(compute_async_test test_compute_async.c)
target_link_libraries(compute_async_test PRIVATE obc_ipc)
target_include_directories(compute_async_test PRIVATE
    ${CMAKE_SOURCE_DIR}/apps/obc/include
)
target_compile_definitions(compute_async_test PRIVATE
    DATA_PATH="$<TARGET_FILE:obc_data>"
    COMPUTE_PATH="$<TARGET_FILE:obc_compute>"
)
add_dependencies(compute_async_test obc_data obc_compute)

add_test(NAME compute_async_test COMMAND compute_async_test)
set_tests_properties(compute_async_test PROPERTIES
    TIMEOUT 30
    RESOURCE_LOCK obc_ipc_sockets
)

add_executable(compute_progress_test test_compute_progress.c)
target_link_libraries(compute_progress_test PRIVATE obc_ipc)
target_include_directories(compute_progress_test PRIVATE
    ${CMAKE_SOURCE_DIR}/apps/obc/include
)
add_dependencies(compute_progress_test obc_compute)

add_test(
    NAME compute_progress_test
    COMMAND compute_progress_test "$<TARGET_FILE:obc_compute>"
)
set_tests_properties(compute_progress_test PROPERTIES
    TIMEOUT 20
    RESOURCE_LOCK obc_ipc_sockets
)

add_executable(data_progress_test test_data_progress.c)
target_link_libraries(data_progress_test PRIVATE obc_ipc)
target_include_directories(data_progress_test PRIVATE
    ${CMAKE_SOURCE_DIR}/apps/obc/include
)
add_dependencies(data_progress_test obc_data)

add_test(
    NAME data_progress_test
    COMMAND data_progress_test "$<TARGET_FILE:obc_data>"
)
set_tests_properties(data_progress_test PROPERTIES
    TIMEOUT 20
    RESOURCE_LOCK obc_ipc_sockets
)

add_executable(mission_progress_test test_mission_progress.c)
target_link_libraries(mission_progress_test PRIVATE obc_ipc)
target_include_directories(mission_progress_test PRIVATE
    ${CMAKE_SOURCE_DIR}/apps/obc/include
)
add_dependencies(mission_progress_test obc_mission)

add_test(
    NAME mission_progress_test
    COMMAND mission_progress_test "$<TARGET_FILE:obc_mission>"
)
set_tests_properties(mission_progress_test PROPERTIES
    TIMEOUT 20
    RESOURCE_LOCK obc_ipc_sockets
)

add_executable(obc_progress_test test_obc_progress.c)
target_link_libraries(obc_progress_test PRIVATE obc_progress)
add_test(NAME obc_progress_test COMMAND obc_progress_test)
set_tests_properties(obc_progress_test PROPERTIES TIMEOUT 5)

add_executable(obc_role_health_test
    test_obc_role_health.c
    ${CMAKE_SOURCE_DIR}/apps/obc/data/src/data_health.c
    ${CMAKE_SOURCE_DIR}/apps/obc/commands/src/commands_health.c
    ${CMAKE_SOURCE_DIR}/apps/obc/mission/src/mission_health.c
    ${CMAKE_SOURCE_DIR}/apps/obc/time/src/time_health.c
)
target_include_directories(obc_role_health_test PRIVATE
    ${CMAKE_SOURCE_DIR}/apps/obc/data/include
    ${CMAKE_SOURCE_DIR}/apps/obc/commands/include
    ${CMAKE_SOURCE_DIR}/apps/obc/mission/include
    ${CMAKE_SOURCE_DIR}/apps/obc/time/include
)
target_link_libraries(obc_role_health_test PRIVATE obc_progress)
add_test(NAME obc_role_health_test COMMAND obc_role_health_test)
set_tests_properties(obc_role_health_test PROPERTIES TIMEOUT 5)

add_executable(obc_telemetry_test
    test_obc_telemetry.c
)

target_link_libraries(obc_telemetry_test
    PRIVATE
        obc_telemetry
)

add_test(
    NAME obc_telemetry_test
    COMMAND obc_telemetry_test
)

set_tests_properties(obc_telemetry_test PROPERTIES TIMEOUT 5)


add_executable(data_telemetry_test
    test_data_telemetry.c
)

target_link_libraries(
    data_telemetry_test
    PRIVATE
        obc_ipc
        obc_telemetry
)

add_dependencies(
    data_telemetry_test
    obc_data
)

add_test(
    NAME data_telemetry_test
    COMMAND data_telemetry_test "$<TARGET_FILE:obc_data>"
)

set_tests_properties(data_telemetry_test PROPERTIES
    TIMEOUT 20
    RESOURCE_LOCK obc_ipc_sockets
)

add_executable(
    mission_telemetry_test
    test_mission_telemetry.c
    ${CMAKE_SOURCE_DIR}/apps/obc/mission/src/payload_commander.c
)

target_include_directories(mission_telemetry_test PRIVATE
    ${CMAKE_SOURCE_DIR}/apps/obc/mission/include
    ${CMAKE_SOURCE_DIR}/apps/obc/radio/include
    ${CMAKE_SOURCE_DIR}/apps/obc/include
    ${CMAKE_SOURCE_DIR}/libs/RadioHandler/include
    ${CMAKE_SOURCE_DIR}/shared/interfaces
    ${CMAKE_SOURCE_DIR}/shared/csp
)

target_link_libraries(
    mission_telemetry_test
    PRIVATE
        obc_telemetry
)

add_test(
    NAME mission_telemetry_test
    COMMAND mission_telemetry_test
)

set_tests_properties(mission_telemetry_test PROPERTIES TIMEOUT 5)

add_executable(mission_state_test test_mission_state.c)
add_dependencies(mission_state_test obc_mission)

add_test(
    NAME mission_state_test
    COMMAND mission_state_test "$<TARGET_FILE:obc_mission>"
)

set_tests_properties(mission_state_test PROPERTIES
    TIMEOUT 20
    RESOURCE_LOCK obc_ipc_sockets
)

add_executable(i2c_protocol_test
    test_i2c_protocol.c
)

target_link_libraries(i2c_protocol_test PRIVATE
    i2c_protocol
)

add_test(
    NAME i2c_protocol_test
    COMMAND i2c_protocol_test
)

set_tests_properties(i2c_protocol_test PROPERTIES
    TIMEOUT 5
)

if(NOT HW_MODE)
    add_executable(stm32_platform_test
        test_stm32_platform.c
        ${CMAKE_SOURCE_DIR}/apps/adcs/Platform/Src/adcs_environment_stm32.c
        ${CMAKE_SOURCE_DIR}/apps/adcs/Platform/Src/adcs_sensors_unavailable.c)
    target_include_directories(stm32_platform_test PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/stm32_support
        ${CMAKE_SOURCE_DIR}/apps/adcs/Application/include
        ${CMAKE_SOURCE_DIR}/shared/interfaces)
    add_test(NAME stm32_platform_test COMMAND stm32_platform_test)
    set_tests_properties(stm32_platform_test PROPERTIES TIMEOUT 5)
endif()

# Manual E22 link test. Keep it out of ctest: it needs the Mac USB peer.
if (HW_MODE)
    add_executable(radio_hardware_test test_radio_hardware.c)
    target_link_libraries(radio_hardware_test PRIVATE platform)
endif()
