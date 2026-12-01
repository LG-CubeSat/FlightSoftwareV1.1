#include "board_registry.h"

#include "csp_commands.h"
#include "i2c_addresses.h"

static const board_descriptor_t boards[] = {
    {
        .name = "ADCS",
        .csp_address = ADCS_ADDRESS,
        .i2c_address = ADCS_I2C_ADDR,
        .command_port = ADCS_CMD_PORT,
        .telemetry_port = ADCS_TELEM_PORT,
        .reset_notice_port = ADCS_STATUS_PORT,
        .services = BOARD_SERVICE_COMMAND | BOARD_SERVICE_TELEMETRY |
                    BOARD_SERVICE_TIME_SYNC | BOARD_SERVICE_RESET_NOTICE |
                    BOARD_SERVICE_SHUTDOWN,
    },
    {
        .name = "THERMALS",
        .csp_address = THERMALS_ADDRESS,
        .i2c_address = THERMALS_I2C_ADDR, // Existing placeholder, pending hardware confirmation.
        .command_port = THERMALS_CMD_PORT,
        .telemetry_port = THERMALS_TELEM_PORT,
        .services = BOARD_SERVICE_COMMAND | BOARD_SERVICE_TELEMETRY,
    },
    {
        .name = "EPS",
        .csp_address = EPS_ADDRESS,
        .i2c_address = BOARD_I2C_ADDRESS_NONE,
        .command_port = EPS_CMD_PORT,
        .telemetry_port = EPS_TELEM_PORT,
        .services = 0U,
    },
};

const board_descriptor_t *board_registry_entries(size_t *count) {
    if (count != NULL) {
        *count = sizeof(boards) / sizeof(boards[0]);
    }
    return boards;
}

const board_descriptor_t *board_registry_find(uint16_t csp_address) {
    size_t count;
    const board_descriptor_t *entries = board_registry_entries(&count);
    for (size_t i = 0; i < count; ++i) {
        if (entries[i].csp_address == csp_address) {
            return &entries[i];
        }
    }
    return NULL;
}
