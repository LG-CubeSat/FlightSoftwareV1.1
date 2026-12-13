/*
Shared CSP node addresses, ports, and wire structs.

Port numbers match docs/satellite_architecture.md (ADCS command = 10,
ADCS telemetry = 20).
*/
#ifndef CSP_COMMANDS_H
#define CSP_COMMANDS_H

#include <stdint.h>
#include <stddef.h>

#define OBC_ADDRESS      1
#define ADCS_ADDRESS     2
#define EPS_ADDRESS      3
#define THERMALS_ADDRESS 4
#define CAMERA           5
#define COMMS            6

// MAKE SURE TO USE PORTS OUTLINED IN README. DONT MAKE THEM UP!
#define ADCS_CMD_PORT    10
#define ADCS_TELEM_PORT  20

#define EPS_CMD_PORT 11
#define EPS_TELEM_PORT 21

#define THERMALS_CMD_PORT 12
#define THERMALS_TELEM_PORT 22

#define ADCS_STATUS_PORT 25 // board-initiated reset notices, telemetry range (20-29)
#define TIME_SYNC_REQUEST_PORT 26

#define THERMALS_TELEMETRY_SENSOR_COUNT (2)

typedef struct {
    uint8_t command_id;
    uint32_t seq;
} command_envelope_t;

/* Here is where you add more CMDs */
typedef enum {
    CMD_MOVE_TO_POSITION = 1, // TODO: remove; this command is stubbed
    CMD_RESET = 2,
    CMD_SHUTDOWN = 3,
    CMD_TIME_SYNC = 4,
    CMD_TAKE_PHOTO = 5,
    // ADCS COMMANDS
    CMD_RESET_IMU = 6,
    CMD_POINT_TO_SUN = 7
} command_id_t;

typedef enum {
    THERMALS_WIRE_COMMAND_SET_TARGET_TEMP = 80,
    THERMALS_WIRE_COMMAND_REQUEST_TELEMETRY = 81
} thermals_wire_command_id_t;

typedef enum {
    EPS_WIRE_COMMAND_REQUEST_TELEMETRY = 90
} eps_wire_command_id_t;

// ------

typedef enum {
    RESET_REASON_OUT_OF_BOUNDS = 1,
    RESET_REASON_WATCHDOG = 2
} reset_reason_t;

/* sent to OBC from MCU, port ADCS_STATUS_PORT. Fire-and-forget: sent after a
   board has already reset itself, not a request for permission. */
typedef struct {
    uint8_t board_addr; // e.g. ADCS_ADDRESS -- which board this is about
    uint8_t reason;      // reset_reason_t
} board_reset_notice_t;

// what the status of ack is
typedef enum {
    ACK = 0,
    NACK = 1
} command_ack_status_t;

typedef struct {
    uint8_t ack_command_id;
    uint32_t ack_seq;
    uint8_t status; /* One wire byte; enum width differs between Pi and STM32. */
} command_ack_t;

_Static_assert(offsetof(command_ack_t, ack_seq) == 4 &&
               offsetof(command_ack_t, status) == 8 &&
               sizeof(command_ack_t) == 12,
               "ADCS command ACK layout must match the existing 12-byte wire format");

/* OBC -> ADCS, port ADCS_CMD_PORT */
typedef struct {
    command_envelope_t envelope;
    int32_t target_position;
} position_command_t;

/* ADCS -> OBC, port ADCS_TELEM_PORT */
typedef struct {
    int32_t current_position;
} position_telemetry_t;

/* OBC -> THERMALS, port THERMALS_CMD_PORT */
typedef struct {
    command_envelope_t envelope;
    float target_temp;
} thermal_command_t;

/* THERMALS -> OBC, port THERMALS_TELEM_PORT */
typedef struct {
    float current_temps[THERMALS_TELEMETRY_SENSOR_COUNT];
    uint32_t valid_sensor_mask;
    float average_temp;
    float target_temp;
    float heater_power_fraction;
    uint8_t target_temp_valid;
} thermals_telemetry_t;

typedef struct {
    command_envelope_t envelope;
    int64_t unix_time_sec;
} time_sync_command_t; // OBC -> board, sent to the board's own CMD Port

typedef struct {
    uint8_t requester_addr; // e.g. ADCS_ADDRESS
} time_sync_request_t;

/* EPS -> OBC telemetry: current simulator payload. */
typedef struct {
    // Sensor snapshot identification.
    uint32_t sensor_timestamp_ms;
    uint32_t sensor_sequence;

    // Validity.
    uint32_t valid_sensor_mask;
    uint32_t valid_estimation_mask;

    // Sensor readings.
    float solar_voltage_v;
    float solar_current_a;
    float solar_shunt_voltage_v;

    float battery_voltage_v;
    float battery_current_a;
    float battery_shunt_voltage_v;
    float battery_temperature_c;

    // Estimation data.
    float solar_power_w;
    float battery_power_w;
    float estimated_power_balance_w;

    float battery_energy_in_wh;
    float battery_energy_out_wh;
    float estimated_state_of_charge_pct;

    float average_solar_power_w;
    float average_battery_current_a;

    float estimated_time_to_empty_h;
    float estimated_time_to_full_h;

    // 1=charging, -1=discharging, 0=idle, 2=invalid.
    int8_t state_of_flow;

    // Estimation status metadata.
    float uptime_min;
    uint8_t valid_estimation_points;
    uint8_t invalid_estimation_points;
    float valid_estimation_points_pct;

    // 0=ERR, 1=SAFE, 2=WARNING, 3=CRITICAL, 4=IDLE, 5=ECLIPSE, 6=NOMINAL, 7=NA.
    uint8_t fault_current_state;
    uint8_t fault_previous_state;
    uint32_t fault_active_warnings;
    uint32_t fault_active_faults;
    // Uses sensor validity bit positions; set means unavailable for fault checks.
    uint32_t fault_unavailable_sensor_mask;
    uint32_t fault_time_in_state_ms;

    
} eps_telemetry_t;

#endif
